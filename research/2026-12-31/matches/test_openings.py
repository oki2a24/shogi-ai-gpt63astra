"""対局を始める前に、戦型の構成と枝元の分離を確かめる。"""
import collections
import json
import unittest

import openings


class OpeningsTest(unittest.TestCase):
    """保存対象を局面単位で検査し、学習や開発の成績に依存させない。"""

    @classmethod
    def setUpClass(cls):
        """全テストが同じ確定前の予定表を参照する。"""
        cls.rows = openings.draw()

    def test_allocation(self):
        """8戦型を各集合に等配分し、凪・響用も本判定から先に指定する。"""
        # why: 少数の有利な戦型を集め直したり本判定の後で開始を選び直したりできないようにする。
        self.assertEqual([r['index'] for r in self.rows], list(range(162, 418)))
        families = '相掛かり 角換わり 矢倉 横歩取り 対四間飛車 対三間飛車 対中飛車 相振り飛車'.split()
        for name, size in [('dev1', 4), ('dev2', 4), ('main', 24)]:
            rows = [r for r in self.rows if r['set'] == name]
            self.assertEqual([r['family'] for r in rows], families * size)
        other = [r for r in self.rows if r['other']]
        self.assertEqual({r['set'] for r in other}, {'main'})
        self.assertEqual(collections.Counter(r['family'] for r in other), dict.fromkeys(families, 8))

    def test_no_transposition(self):
        """先後の分岐が揃った局面から開始まで、合流も鏡像も許さない。"""
        # why: 終端が違っても開発側と同じ枝元を使うと本判定が独立しない。
        self.assertEqual(len(openings.league.starts), 162)
        seen = set()

        def remember(pos, fresh):
            board = frozenset(((10-x, y), pc) for (x, y), pc in pos.board.items())
            if fresh:
                self.assertNotIn(pos.key(), seen)
            seen.add(pos.key())
            seen.add((pos.turn, board, frozenset(pos.hand.items())))

        for line in openings.league.starts:
            pos, _ = openings.sample.replay(line.split())
            remember(pos, False)
        for row in self.rows:
            moves = row['opening'].split()
            branch = row['branch'].split()
            self.assertEqual(branch, moves[:-4])
            pos, repeat = openings.sample.replay(branch)
            self.assertFalse(repeat)
            remember(pos, True)
            for move in moves[-4:]:
                pos = pos.play(move)
                remember(pos, True)
            self.assertFalse(pos.checked() or pos.lost() or pos.declare())

    def test_family(self):
        """盤上の飛車、角、持駒で戦型の取り違えを検出する。"""
        # why: 名前だけを均等に並べて同じ戦型に偏るのを防ぐ。
        for row in self.rows:
            p, _ = openings.sample.replay(row['opening'].split())
            family = row['family']
            rooks = {side: x for (x, _), (side, piece) in p.board.items() if piece == 'R'}
            self.assertEqual(rooks[0], 7 if family == '相振り飛車' else 2)
            self.assertEqual(rooks[1], {'対四間飛車': 4, '対三間飛車': 3, '対中飛車': 5,
                                        '相振り飛車': 4}.get(family, 8))
            if family == '角換わり':
                self.assertEqual([p.hand[s, 'B'] for s in (0, 1)], [1, 1])
            if family == '矢倉':
                self.assertEqual(p.board[7, 7], (0, 'S'))
            if family == '横歩取り':
                self.assertIn('2d3d', row['opening'].split())

    def test_prior_games(self):
        """提出対局の序盤で既に出現した局面も分岐から外す。"""
        # why: 過去の開始番号が違っても実戦で進んだ先に合流する場合がある。
        import re
        report = (openings.ROOT / 'README.md').read_text()
        branches = {openings.sample.identity(openings.sample.replay(r[key].split())[0])
                    for r in self.rows for key in ('branch', 'opening')}
        count = 0
        for line in report.splitlines():
            if not line.startswith('| ') or ' 対 ' not in line:
                continue
            for path in re.findall(r'\]\(([^)]+\.jsonl)\)', line):
                for game in map(json.loads, (openings.ROOT/path).read_text().splitlines()):
                    pos = openings.sample.Position()
                    moves = game['opening'].split() + [m[0] for m in game['moves']]
                    for m in moves[:26]:
                        if m in ('resign', 'win'):
                            break
                        pos = pos.play(m)
                        self.assertNotIn(openings.sample.identity(pos), branches, msg=path)
                    count += 1
        self.assertEqual(count, 1580)

    def test_frozen(self):
        """全件を再生成して保存済みの番号・手順・集合に照合する。"""
        # why: 再開時に乱数の実装や戦型定義が変わっても同じ対局として扱わない。
        self.assertEqual(self.rows, list(map(json.loads, openings.FILE.read_text().splitlines())))
