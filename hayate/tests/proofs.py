"""USIから詰将棋の攻め手を取り出し、別実装の審判で全応手を検査する。"""
from pathlib import Path
import sys
import unittest

import usi

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'minamo/tests'))
from referee import Position


class Proofs(unittest.TestCase):
    """代表手順に出てこない合駒や玉の逃げも含めて検査する。"""

    def setUp(self):
        """通常のUSIと同じ接続を用意する。"""
        self.client = usi.Session()
        self.client.setUp()
        self.addCleanup(self.client.tearDown)

    def prove(self, sfen, pos, moves, remaining, line):
        """全応手のそれぞれについて持ち手数以内で詰むことをたどる。"""
        self.assertGreater(remaining, 0, moves)
        if not line:
            request = 'position sfen ' + sfen + (' moves ' + ' '.join(moves) if moves else '')
            self.client.send(request, 'go mate 1000')
            reply = self.client.read('checkmate')[-1]
            line = reply.split()[1:]
        self.assertTrue(line)
        self.assertNotIn(line[0], ('nomate', 'timeout'))
        self.assertLessEqual(len(line), remaining)
        checked = pos.play(line[0])
        self.assertTrue(checked.checked())
        replies = list(checked.options())
        if not replies:
            self.assertEqual(len(line), 1)
            return 1
        self.assertGreaterEqual(len(line), 3)
        self.assertIn(line[1], [m for m, _ in replies])
        longest = 0
        for move, child in replies:
            child_line = line[2:] if move == line[1] else []
            n = self.prove(sfen, child, moves+[line[0], move], remaining-2, child_line)
            longest = max(longest, n+2)
        return longest

    def test_all_defenses(self):
        """1手・3手・7手詰めを先後の両方で確認する。"""
        # why: 一つの協力的な受けを詰ませるだけでは、詰みを証明したことにならない。
        for sfen, depth in [
            ('7lk/7p1/7S1/9/9/9/9/9/K8 b GP 1', 1),
            ('8k/9/9/9/9/9/1s7/1P7/KL7 w gp 1', 1),
            ('3lkl3/3p1p3/4b4/3NR4/9/9/9/9/K8 b l 1', 3),
            ('8k/9/9/9/9/4rn3/4B4/3P1P3/3LKL3 w L 1', 3),
            ('7l1/6ppk/9/9/9/9/9/7R1/K8 b GS 1', 7),
            ('8k/1r7/9/9/9/9/9/KPP6/1L7 w gs 1', 7),
        ]:
            with self.subTest(sfen=sfen):
                self.assertEqual(self.prove(sfen, Position(sfen), [], depth, []), depth)


if __name__ == '__main__':
    unittest.main()
