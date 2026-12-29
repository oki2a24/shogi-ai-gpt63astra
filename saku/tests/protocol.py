"""標準入出力だけで朔の動作を検査する。"""
import events
import sys
import os
import unittest
sys.path.insert(0,str(events.root/'hayate/tests'))
os.environ.setdefault('ENGINE',str(events.home/'Saku'))
import usi
from proofs import Proofs

class Dialog(usi.Session):
    """既存USI試験に機種固有の応答と不正入力の検査を加える。"""

    def test_sequence(self):
        """任意の合法手に候補を限定し、不正な局面で状態を失わないことを確認する。"""
        # why: 入力の一部だけを反映すると応答がGUIの局面からずれる。
        self.assertIn('id name Saku 1.0',self.ident)
        self.send('position startpos moves 7g7f','go nodes 3000 searchmoves 3c3d 3c3d')
        rows=self.read('bestmove')
        self.assertEqual(rows[-1],'bestmove 3c3d')
        self.assertLessEqual(int(rows[-2].split(' nodes ')[1].split()[0]),3000)
        for text in ['startpos moves 2g2f 2g2f','sfen nope','startpos moves S*8b']:
            self.send('position '+text,'go depth 2 searchmoves 8c8d')
            self.assertIn('invalid',self.read('info string')[-1])
            self.assertEqual(self.read('bestmove')[-1],'bestmove 8c8d')

    def test_empty(self):
        """非合法手だけの候補には投了を返す。"""
        # why: searchmovesの誤りで指定外の指し手を返さない。
        self.send('position startpos','go movetime 150 searchmoves 5i5a')
        self.assertEqual(self.read('bestmove')[-1],'bestmove resign')

if __name__=='__main__':unittest.main()
