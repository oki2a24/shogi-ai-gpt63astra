"""小さな自己対局を実行し、学習データの再現性と形式を確かめる。"""
from pathlib import Path
import subprocess
import unittest


class Sampling(unittest.TestCase):
    """対局を実行する順番から独立しているかを調べる。"""

    def test_determinism(self):
        """スレッド数を変えても同じ局面と勝敗を記録する。"""
        # why: 探索表や乱数が他局から混ざると調整前の実験を再現できなくなる。
        path = Path(__file__).resolve().parents[1] / 'build/sample'
        a, b = (subprocess.check_output([path, '7', '2', '700', str(n)], text=True)
                for n in (1, 2))
        self.assertEqual(a, b)
        self.assertGreater(len(a.splitlines()), 10)
        for line in a.splitlines():
            g, i, v, result, board, side, stock, number = line.split()
            self.assertIn(int(g), (7, 8))
            self.assertTrue(12 <= int(i) < 256)
            self.assertLessEqual(abs(int(v)), 31500)
            self.assertIn(int(result), (-1, 0, 1))
            self.assertEqual(board.count('/'), 8)
            self.assertIn(side, ('b', 'w'))
            self.assertEqual(number, '1')


if __name__ == '__main__':
    unittest.main()
