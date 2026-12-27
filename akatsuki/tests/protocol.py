"""独立したUSIクライアントから暁の標準入出力を検証する。"""
import os
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
os.environ.setdefault('ENGINE', str(ROOT/'Akatsuki'))
sys.path.insert(0, str(ROOT.parent/'hayate/tests'))
import usi


class Protocol(usi.Session):
    """USI共通の回帰試験に暁の識別と不正入力の検査を加える。"""

    def test_sequence(self):
        """独立した名前で起動し、一部だけ不正な棋譜でも前局面を維持する。"""
        # why: GUIが候補を限定したとき、直前の有効な局面で指定手を読める必要がある。
        self.assertIn('id name Akatsuki 1.0', self.ident)
        self.send('position startpos moves 7g7f', 'position startpos moves 7g7f 7g7f')
        self.assertIn('invalid', self.read('info string')[-1])
        self.send('go nodes 1200 searchmoves 8c8d')
        lines = self.read('bestmove')
        self.assertEqual(lines[-1], 'bestmove 8c8d')
        info = [s.split() for s in lines if s.startswith('info depth ')]
        self.assertTrue(info)
        self.assertLessEqual(int(info[-1][info[-1].index('nodes')+1]), 1200)

    def test_book(self):
        """解析時は初手から探索し、該当する候補がなければ投了を返す。"""
        # why: 存在しない候補を暗黙に全手へ広げるとGUIでの制限を破る。
        self.assertIn('option name UseBook type check default true', self.ident)
        self.send('position startpos', 'go movetime 300')
        self.assertEqual(self.read('bestmove')[-1], 'bestmove 2g2f')
        self.send('go depth 3')
        self.assertTrue(any('depth 3 ' in x for x in self.read('bestmove')))
        self.send('go movetime 100 searchmoves 1a1b')
        self.assertEqual(self.read('bestmove')[-1], 'bestmove resign')
        self.send('setoption name UseBook value false', 'go movetime 150')
        self.assertTrue(any('info depth ' in x for x in self.read('bestmove')))


if __name__ == '__main__':
    unittest.main()
