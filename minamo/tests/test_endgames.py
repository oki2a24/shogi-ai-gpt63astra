"""王手の証明を別実装で検査する際の見逃しを防ぐ。"""
import unittest

from endgames import certify
from referee import Position


class EndgameTest(unittest.TestCase):
    """代表手順だけでは検出できない不正な解答も拒否する。"""

    def test_defense(self):
        """合駒を省略した解答と本当の詰みを区別する。"""
        # why: 盤上で王手が続いていても別の受け方で逃げられれば詰みではない。
        p = Position('3lkl3/3p1p3/4b4/3NR4/9/9/9/9/K8 b l 1')
        with self.assertRaises(ValueError):
            certify(p, ['5d5c+'], lambda _: [])
        self.assertEqual(certify(p, ['5d5c+', 'L*5b', '5c5b'], lambda _: []), (3, 1))

    def test_illegal(self):
        """王手以外の手、打ち歩詰めを含む解答を拒否する。"""
        # why: 探索側の誤りが検査にそのまま通らないようにする。
        p = Position('7lk/7p1/7S1/9/9/9/9/9/K8 b GP 1')
        for m in ['9i8i', 'P*1b', 'G*3d']:
            with self.assertRaises(ValueError):
                certify(p, [m], lambda _: [])
        self.assertEqual(certify(p, ['G*1b'], lambda _: []), (1, 0))

    def test_alternative(self):
        """香合いの手順しかないときは歩合いを追加で検証する。"""
        # why: 代表手順が正しいだけで他の応手も詰むと決めつけてはいけない。
        p = Position('3lkl3/3p1p3/4b4/3NR4/9/9/9/9/K8 b lp 1')
        line = ['5d5c+', 'L*5b', '5c5b']
        with self.assertRaises(ValueError):
            certify(p, line, lambda _: [])
        alternatives = {('5d5c+', 'P*5b'): ['5c5b']}
        self.assertEqual(certify(p, line, alternatives.get), (3, 2))


if __name__ == '__main__':
    unittest.main()
