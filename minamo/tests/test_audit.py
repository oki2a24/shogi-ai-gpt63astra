"""対局記録の検算で、組み合わせや結果の取り違えを検出する。"""
import unittest

from audit import summarize


def sample(side):
    """互いに一手ずつ指し、先手が投了する対局を返す。"""
    return {'opening': '', 'index': 0, 'candidate': side, 'winner': 1, 'reason': 'resign',
            'book': False, 'ms': 300, 'overhead': 30,
            'moves': [['2g2f', 12.3, 2], ['8c8d', 15, 3], ['resign', 1, 0]]}


class AuditTest(unittest.TestCase):
    """勝敗と持ち時間を着手列から復元する。"""

    def test_colors(self):
        """先後の入れ替えと両者の時計を検査する。"""
        # why: 開始局面の手数が奇数の場合にも候補側の消費時間を集計したい。
        a, b = sample(0), sample(1)
        a['index'] = b['index'] = 16
        a['opening'] = b['opening'] = '7g7f 3c3d 5g5f 8c8d 2h5h 5c5d 5f5e 5d5e 8h5e 2b5e 5h5e'
        for game in (a, b):
            game['moves'] = [['6a5b', 3.2, 4], ['resign', 7.6, 0]]
            game['winner'] = 1
        report = summarize([a, b])
        self.assertEqual(report['by_side'], [[0, 1, 0], [1, 0, 0]])
        self.assertEqual(report['responses'], [2, 2])
        self.assertEqual(report['max_ms'], [7.6, 7.6])

    def test_changed_record(self):
        """着手列と申告の矛盾を許さない。"""
        # why: 時間超過を勝ちとする記録や途中欠損を集計から除外せずエラーにする。
        for key, value in [('winner', 0), ('reason', 'no_moves'), ('moves', []),
                           ('moves', [['2g2f', 311, 3]]), ('moves', [['2g2d', 1, 1]]),
                           ('opening', '7g7f'), ('overhead', 50)]:
            game = sample(0)
            game[key] = value
            with self.assertRaises(ValueError):
                summarize([game, sample(1)])

    def test_pairing(self):
        """先後の片方の欠落や重複があれば集計しない。"""
        # why: 特定の戦型の手番が偏った比較による見かけの勝ち越しを防ぐ。
        for games in [[], [sample(0)], [sample(1), sample(1)]]:
            with self.assertRaises(ValueError):
                summarize(games)


if __name__ == '__main__':
    unittest.main()
