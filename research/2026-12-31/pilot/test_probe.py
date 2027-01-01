"""USI応答、初期化と中断後の継続を検査する。"""
import json
from pathlib import Path
import tempfile
import unittest

import probe
import sample


class Probes(unittest.TestCase):
    """手番視点の評価と実際に選んだ手の対応を検証する。"""

    def test_white(self):
        """最後に完了した深さの評価を後手視点のまま取り出す。"""
        # why: 先手視点に直すと、後手の悪手を改善と取り違える。
        lines = ['info depth 1 nodes 20 time 1 nps 20000 score cp 12 pv 8c8d',
                 'info depth 2 nodes 70 time 1 nps 70000 score cp -31 pv 3c3d 2g2f',
                 'bestmove 3c3d']
        pos = sample.Position().play('7g7f')
        self.assertEqual(probe.parse(lines, pos, 2170),
                         dict(move='3c3d', depth=2, nodes=70, kind='cp', score=-31,
                              pv=['3c3d', '2g2f']))

    def test_mate(self):
        """詰みの符号と距離を通常点から区別する。"""
        # why: 探索内部の大きな値や詰み手数を通常点に混ぜると差分が壊れる。
        lines = ['info depth 3 nodes 140 time 1 nps 140000 score mate -4 pv 7g7f',
                 'bestmove 7g7f']
        result = probe.parse(lines, sample.Position(), 2170)
        self.assertEqual((result['kind'], result['score']), ('mate', -4))

    def test_reject(self):
        """不正な局面、予算超過、主変化の取り違えと途中の反則を拒む。"""
        # why: 古い局面での応答や合法な先頭手に続く反則を保存させない。
        info = 'info depth 1 nodes 60 time 1 nps 60000 score cp 15 pv 7g7f'
        best = 'bestmove 7g7f'
        for lines in [[best], ['info string invalid position', info, best],
                      [info, 'bestmove 2g2f'], [info + ' 7f7e', best],
                      [info.replace('nodes 60', 'nodes 2171'), best]]:
            with self.subTest(lines=lines), self.assertRaises(ValueError):
                probe.parse(lines, sample.Position(), 2170)

    def test_no_iteration(self):
        """上限で初回の反復も完了しないときは候補手だけを保存する。"""
        # why: 返された合法手に0点の評価や未報告の読み筋を付けると教師が汚れる。
        conditions = ((1, None),)
        plan = [dict(history='7g7f')]
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / 'short.jsonl'
            self.assertEqual(probe.run(path, plan, conditions), 1)
            result = probe.load(path, plan, conditions)[0]['1']
            sample.Position().play('7g7f').play(result['move'])
            self.assertEqual((result['kind'], result['score'], result['pv']),
                             ('incomplete', None, []))
            self.assertEqual((result['depth'], result['nodes']), (0, 0))
            self.assertGreater(probe.audit(path, plan, conditions), 0)
            self.assertEqual(probe.run(path, plan, conditions), 0)
            with self.assertRaises(ValueError):
                probe.validate(dict(result, score=0), sample.Position().play('7g7f'), 1)

    def test_missing_info(self):
        """反復が完了する条件での情報欠落を未完了として受け入れない。"""
        # why: 通信障害や情報行の欠落と、予算切れによる手だけの応答を区別する。
        from unittest.mock import Mock
        dialog = Mock()
        dialog.read.side_effect = [['readyok'], ['bestmove 7g7f']]
        with self.assertRaises(ValueError):
            probe.search(dialog, '', 2170)

    def test_reset(self):
        """異なる探索を挟み、同じ条件に戻した応答を比べる。"""
        # why: 初期化漏れで置換表や履歴の学習が予算間に持ち越されるのを防ぐ。
        with probe.engine() as dialog:
            first = probe.search(dialog, '7g7f', 2170)
            self.assertTrue(first)
            probe.search(dialog, '7g7f 3c3d', 20000)
            self.assertEqual(first, probe.search(dialog, '7g7f', 2170))

    def test_resume(self):
        """保存した先頭行を維持し、別の標本や壊れた行への追記を拒む。"""
        # why: 中断後に探索を二重に数えたり、手順の異なる結果を混ぜたりしない。
        plan = sample.draw()[:2]
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / 'pilot.jsonl'
            self.assertEqual(probe.run(path, plan[:1]), 1)
            first = path.read_bytes()
            self.assertEqual(probe.run(path, plan), 1)
            self.assertTrue(path.read_bytes().startswith(first))
            self.assertEqual(probe.run(path, plan), 0)
            self.assertEqual(len(path.read_text().splitlines()), 2)
            with self.assertRaises(ValueError):
                probe.run(path, plan[::-1])
            row = json.loads(first)
            del row['160000']
            path.write_text(json.dumps(row) + '\n')
            with self.assertRaises(ValueError):
                probe.run(path, plan)

    def test_direct(self):
        """探索器を直接呼ぶ経路で手番側の点数の書き換えを検出する。"""
        # why: 同じ誤ったUSI変換を繰り返すだけでは再現しても誤りに気付けない。
        plan = [dict(history='7g7f', id=1)]
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / 'results.jsonl'
            probe.run(path, plan)
            self.assertGreater(probe.audit(path, plan), 0)
            row = json.loads(path.read_text())
            row['20000']['score'] += 1
            path.write_text(json.dumps(row) + '\n')
            with self.assertRaises(ValueError):
                probe.audit(path, plan)

    def test_missing(self):
        """途中の記録を完了と判定しない。"""
        # why: 集計の分母が減っても成功に見えるのを防ぐ。
        with tempfile.TemporaryDirectory() as tmp:
            with self.assertRaises(ValueError):
                probe.audit(Path(tmp) / 'absent', [dict(history='7g7f')])

    def test_forced(self):
        """同じ上限で別々の合法手だけを読ませ、最善手と主変化を検査する。"""
        # why: 指定手が無視されると自由探索同士を比較してしまう。
        with probe.engine() as dialog:
            for move in ('1c1d', '9c9d'):
                r = probe.search(dialog, '7g7f', 2170, move)
                self.assertEqual((r['move'], r['pv'][0]), (move, move))

    def test_illegal_request(self):
        """非合法手や複数手を候補1手として送らない。"""
        # why: エンジンが無効な候補を読み飛ばしても、異なる指定で結果を残さない。
        with probe.engine() as dialog:
            for move in ('7g7f', '3c3d 8c8d', '3c3d\ngo depth 5'):
                with self.assertRaises(ValueError):
                    probe.search(dialog, '7g7f', 2170, move)

    def test_conditions(self):
        """同じ局面の候補別の保存、再開、入れ替えと評価値の改変を検査する。"""
        # why: 2候補の手番側の差の正負を取り違えた記録を教師にしない。
        plan = [dict(id=1, history='7g7f', a='1c1d', b='9c9d')]
        conditions = ((2170, 'a'), (2170, 'b'), (5000, None))
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / 'compare.jsonl'
            self.assertEqual(probe.run(path, plan, conditions), 1)
            row = json.loads(path.read_text())
            self.assertEqual(set(row) - set(plan[0]), {'2170_a', '2170_b', '5000'})
            self.assertEqual(probe.run(path, plan, conditions), 0)
            self.assertGreater(probe.audit(path, plan, conditions), 0)
            with self.assertRaises(ValueError):
                probe.run(path, plan, ((2170, 'a'), (2170, 'b'), (6000, None)))
            row['2170_b']['score'] += 1
            path.write_text(json.dumps(row) + '\n')
            with self.assertRaises(ValueError):
                probe.audit(path, plan, conditions)
            row['2170_a'], row['2170_b'] = row['2170_b'], row['2170_a']
            path.write_text(json.dumps(row) + '\n')
            with self.assertRaises(ValueError):
                probe.load(path, plan, conditions)


if __name__ == '__main__':
    unittest.main()
