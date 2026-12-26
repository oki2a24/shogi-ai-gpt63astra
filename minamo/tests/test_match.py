"""対局記録の採点と時計を検査する。"""
import unittest
from match import History, STARTS, play_game
from referee import Position


class MatchTest(unittest.TestCase):
    """先後の勝敗を独立に判定する。"""

    def test_openings(self):
        """対局に使う局面を再生する。"""
        # why: 初期手順が反則だと比較相手の反則とは区別できない。
        self.assertGreaterEqual(len(STARTS), 16)
        for moves in STARTS:
            pos = Position()
            for m in moves.split():
                pos = pos.play(m)
            self.assertFalse(pos.lost())

    def test_draw(self):
        """通常の千日手を確認する。"""
        # why: 過去の同一局面を一度見ただけで引き分けにしてはならない。
        p = Position()
        history = History(p)
        for i, m in enumerate('5i5h 5a5b 5h5i 5b5a'.split() * 3):
            p = p.play(m)
            self.assertEqual(history.add(p), None if i < 11 else 'draw')

    def test_fresh_openings(self):
        """追加比較が既出局面への合流や同じ手番の重複になっていないか確認する。"""
        # why: 手順だけが異なる同一局面を新しい比較対象として数えない。
        seen = set()
        for start in STARTS:
            p = Position()
            for m in start.split():
                p = p.play(m)
            self.assertNotIn(p.key(), seen)
            seen.add(p.key())
        self.assertGreaterEqual(len(seen), 48)

    def test_perpetual(self):
        """先後どちらの連続王手も反則負けになる。"""
        # why: 最後に指した側が王手をかけ続けた側とは限らない。
        for sfen, moves, loser in [
                ('4k4/9/4R4/9/9/9/9/9/K8 w - 1', '5a6a 5c6c 6a5a 6c5c', 0),
                ('8k/9/9/9/9/9/3r5/9/4K4 w - 1', '6g5g 5i6i 5g6g 6i5i', 1)]:
            p = Position(sfen)
            history = History(p)
            for m in moves.split() * 3:
                p = p.play(m)
                outcome = history.add(p)
            self.assertEqual(outcome, loser)

    def test_scoring(self):
        """対局相手の先後を替えた場合も勝敗を正しく記録する。"""
        # why: 投了・時間超過・反則はその着手者が負け、手数上限は勝敗保留。
        def first(command):
            return '7g7f', 20.0, 3

        for reply, reason in [(('resign', 3, 1), 'resign'), (('1a1i', 3, 1), 'illegal'),
                              (('3c3d', 110, 1), 'time')]:
            result = play_game([first, lambda c: reply], '', 100, 2)
            self.assertEqual((result['winner'], result['reason']), (0, reason))
        result = play_game([first, lambda c: ('3c3d', 15, 2)], '', 100, 2)
        self.assertEqual((result['winner'], result['reason']), (None, 'limit'))


if __name__ == '__main__':
    unittest.main()
