"""学習に使う手と評価専用データの境界を検査する。"""
import unittest

import dataset
import sample


class Data(unittest.TestCase):
    """勝敗、手番視点と教師を付ける位置を検証する。"""

    def test_teacher(self):
        """直前までの手順には無効値、後手番の評価には元の符号を使う。"""
        # why: 元の勝敗と手番の取り違えや、隣接していない手への多重更新を防ぐ。
        row = dict(id=3, ply=1, turn=1, history='7g7f', played='3c3d', source_cp=-4)
        game = b'3 -1 7g7f/32000 3c3d/-4 8h2b+/66'
        self.assertEqual(dataset.teacher(row, game, -52), '3 -1 7g7f/32000 3c3d/-52')
        for key, bad in [('turn', 0), ('id', 10), ('history', '2g2f'), ('source_cp', 4)]:
            with self.assertRaises(ValueError):
                dataset.teacher({**row, key: bad}, game, -52)

    def test_reserved(self):
        """検査用の局では全手を再生し、既出局面にラベルを付けない。"""
        # why: 元の識別子が更新用でも検査局は学習器の検証集合へ送る必要がある。
        blocked = sample.identity(sample.Position().play('7g7f'))
        line = b'34481 1 7g7f/32000 3c3d/-5 8h2b+/60'
        seen = {blocked}
        self.assertEqual(dataset.validation(line, seen),
                         '344810 1 7g7f/32000 3c3d/32000 8h2b+/60')
        self.assertEqual(dataset.validation(line, seen),
                         '344810 1 7g7f/32000 3c3d/32000 8h2b+/32000')
        with self.assertRaises(ValueError):
            dataset.validation(b'34001 1 7g7f/32', set())


if __name__ == '__main__':
    unittest.main()
