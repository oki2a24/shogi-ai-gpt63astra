"""検証用の対局判定を、エンジンを起動せず検査する。"""
import unittest

from referee import Position, Illegal


class Rules(unittest.TestCase):
    """対局の進行と終局理由を検証する。"""

    def test_count(self):
        """初期局面から3手先の手順を数える。"""
        # why: 利きと障害物の判定が誤ると合法手を反則負けと記録してしまう。
        p = Position()
        self.assertEqual(len(list(p.options())), 30)
        self.assertEqual(sum(1 for _, q in p.options() for _, r in q.options()
                             for _ in r.options()), 25470)

    def test_drop(self):
        """捕獲、成り、駒台からの再利用を検証する。"""
        # why: 成駒を取った側には元の駒が戻り、二歩は両者とも禁止される。
        p = Position()
        for m in '7g7f 3c3d 8h2b+ 3a2b B*6e B*4e'.split():
            p = p.play(m)
        with self.assertRaises(Illegal):
            p.play('B*5e')
        p = Position().play('2g2f').play('3c3d').play('2f2e').play('8c8d').play('2e2d')
        p = p.play('2c2d').play('2h2d').play('8d8e')
        with self.assertRaises(Illegal):
            p.play('P*3f')
        self.assertIsNotNone(p.play('P*2g'))

    def test_checks(self):
        """王手放置、打ち歩詰め、即詰みを区別する。"""
        # why: 盤端での合駒や反則が勝敗を逆転させる。
        p = Position('4k4/9/9/9/9/9/9/9/4R3K w p 1')
        with self.assertRaises(Illegal):
            p.play('P*3h')
        self.assertFalse(p.play('P*5c').checked())
        p = Position('7lk/7p1/7G1/9/9/9/9/9/K8 b PG 1')
        with self.assertRaises(Illegal):
            p.play('P*1b')
        self.assertTrue(p.play('G*1b').lost())

    def test_pin(self):
        """自玉の露出、強制成り、行き所のない駒打ちを検証する。"""
        # why: 駒の動きが正しくても合法とは限らない。
        p = Position('k3r4/3P5/9/9/9/9/9/4S4/4K4 b NL 1')
        for text in ('5h4g', '6b6a', 'L*1a', 'N*2b', 'P*6e', '5h5g+', '9a8a'):
            with self.assertRaises(Illegal, msg=text):
                p.play(text)
        self.assertIsNotNone(p.play('6b6a+'))

    def test_declare(self):
        """入玉宣言の点数・駒数を判定する。"""
        # why: 終局宣言の誤りはその時点で負けになる。
        self.assertTrue(Position('K8/LLLLSSSSG/4G4/9/9/9/9/9/8k b 2RB3P 1').declare())
        self.assertFalse(Position('K8/LLLLSSSSG/4G4/9/9/9/9/9/8k b 2RB2P 1').declare())


if __name__ == '__main__':
    unittest.main()
