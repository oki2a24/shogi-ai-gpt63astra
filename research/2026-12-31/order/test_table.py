"""学習する18区分と点数の向きの試験。"""
import unittest

import holdout
import sample
import table


class Table(unittest.TestCase):
    """駒打ち、手番、距離区分、勝ち越しの扱いを検査する。"""

    def test_feature(self):
        """手番を入れ替えたときに自玉と敵玉を取り違えない。"""
        # why: 後手の駒打ちに先手の玉の守りを学習させない。
        pos = sample.Position()
        self.assertEqual(table.feature(pos, '5i5h'), 2)
        self.assertEqual(table.feature(pos, '7g7f'), 5)
        self.assertEqual(table.feature(pos, 'S*7c'), 15)
        self.assertEqual(table.feature(pos, 'P*5e'), 13)
        self.assertEqual(table.feature(pos.play('7g7f'), 'S*3g'), 15)
        self.assertEqual(table.feature(pos.play('7g7f'), '5a5b'), 2)

    def test_score(self):
        """優先候補の区分に正の加点を与え、同じ区分同士を数えない。"""
        # why: 無関係な同一区分の例が点数に混ざると、少数例の縮小量が変わる。
        weights = table.fit([(0, 1), (0, 1), (1, 0), (0, 0), (2, 2)])
        self.assertEqual(weights, [-72, 72] + [0]*16)
        self.assertEqual(table.fit([]), [0]*18)
        self.assertEqual(table.fit([(1, 0)]*8)[0], 400)

    def test_training(self):
        """学習した加点は有界で、正負が両方ある。"""
        # why: 検査局を参照しない固定の優先表だけでモデルを再構成できることを確かめる。
        weights = table.fit(table.training())
        self.assertEqual(len(weights), 18)
        self.assertTrue(-800 < min(weights) < 0 < max(weights) < 800)


if __name__ == '__main__':
    unittest.main()
