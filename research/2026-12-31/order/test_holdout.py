"""学習と評価を混ぜず、新規棋譜から同じ検査集合を得るための試験。"""
from collections import Counter
import gzip
import unittest

import holdout
import sample


class Holdout(unittest.TestCase):
    """新規の局番号、割当、除外対象を検査する。"""

    def test_source(self):
        """不足・順序違い・学習局の混入を拒む。"""
        # why: 生成開始番号を誤っても検査用として受け入れない。
        games = [f'{i} 0 7g7f/32000'.encode() for i in range(34000, 34480)]
        for bad in [games[:-1], games[::-1], [b'33999 0', *games[1:]]]:
            with self.assertRaises(ValueError):
                holdout.select(bad, set())

    def test_quotas(self):
        """先後ごとに200件ずつ、長さと序盤条件を固定して採る。"""
        # why: 序盤の条件や短い棋譜の割合で比較結果が偏らないようにする。
        games = gzip.decompress((holdout.HERE / 'games.txt.gz').read_bytes()).splitlines()
        plan = holdout.select(games, set())
        self.assertEqual(len(plan), 400)
        self.assertEqual(len({r['id'] for r in plan}), 400)
        counts = Counter()
        keys = set()
        for row in plan:
            i, ply = row['id'], row['ply']
            self.assertTrue(34000 <= i < 34480)
            self.assertNotEqual(row['source_cp'], 32000)
            self.assertEqual(row['turn'], ply % 2)
            counts[ply % 2, i % 4 == 2, (ply >= 40) + (ply >= 90)] += 1
            keys.add(sample.identity(sample.replay(row['history'].split())[0]))
        self.assertEqual(len(keys), 400)
        for turn in (0, 1):
            for rare, target in [(True, [17, 17, 16]), (False, [50, 50, 50])]:
                self.assertEqual([counts[turn, rare, k] for k in range(3)], target)
        first = sample.identity(sample.replay(plan[0]['history'].split())[0])
        other = holdout.select(games, {first})
        self.assertNotIn(first, {sample.identity(sample.replay(r['history'].split())[0])
                                 for r in other})


if __name__ == '__main__':
    unittest.main()
