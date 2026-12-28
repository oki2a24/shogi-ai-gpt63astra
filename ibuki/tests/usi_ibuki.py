"""独立したUSIクライアントと審判で検査する。"""
from pathlib import Path
import sys
import os
import unittest
ROOT=Path(__file__).resolve().parents[1]
os.environ.setdefault('ENGINE',str(ROOT/'Ibuki'))
sys.path[:0]=[str(ROOT.parent/'hayate/tests'),str(ROOT.parent/'minamo/tests')]
import usi
from referee import Position

class Protocol(usi.Session):
    """既存の共通試験に伊吹の識別と定跡を加える。"""

    def test_sequence(self):
        """識別と候補制限、不正局面からの復帰を確認する。"""
        # why: 不正な着手が含まれたときに、それ以前の局面まで壊してはいけない。
        self.assertIn('id name Ibuki 1.0',self.ident)
        self.send('position startpos moves 7g7f','go nodes 1200 searchmoves 8c8d')
        lines=self.read('bestmove')
        self.assertEqual(lines[-1],'bestmove 8c8d')
        tokens=lines[-2].split()
        self.assertLessEqual(int(tokens[tokens.index('nodes')+1]),1200)
        self.send('position startpos moves 7g7f 7g7f','go depth 2 searchmoves 3c3d')
        self.assertIn('invalid',self.read('info string')[-1])
        self.assertEqual(self.read('bestmove')[-1],'bestmove 3c3d')

    def test_opening(self):
        """全定跡を別実装でも再生する。"""
        # why: 手順前後があると同じ局面に異なる候補が登録される。最初の手を優先する。
        book={}
        for line in (ROOT/'src/book.inc').read_text().splitlines():
            p=Position()
            moves=[]
            for m in line.strip('",').split():
                if p.key() not in book:
                    book[p.key()]=m
                    self.send('position startpos moves '+' '.join(moves),'go movetime 300')
                    self.assertEqual(self.read('bestmove'),['bestmove '+m])
                p=p.play(m)
                moves.append(m)
        self.assertGreater(len(book),50)
        print('定跡',len(book),'局面')

if __name__=='__main__':
    unittest.main()
