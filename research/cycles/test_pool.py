"""新しい開始集合を過去の割り当てと照合する。"""
import unittest
import pool


class PoolTest(unittest.TestCase):
    """8戦型の配分と再現の範囲を検証する。"""

    def test_batch(self):
        """第14回の予備までを対象として後の対局の影響を除く。"""
        # why: 後続の開発戦を再現用入力に加えると同じ開始を生成できない。
        rows = list(pool.draw(14,834,8))
        self.assertEqual([r['index'] for r in rows],list(range(834,898)))
        self.assertEqual([r['family'] for r in rows],list(pool.extra.openings.FAMILIES)*8)
        for row in rows:
            words = row['opening'].split()
            self.assertEqual(row['branch'].split(),words[:-4])
            pos, repeat = pool.extra.openings.sample.replay(words)
            self.assertFalse(repeat or pos.lost() or pos.checked() or pos.declare())
