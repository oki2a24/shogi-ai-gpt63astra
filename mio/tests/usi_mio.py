"""USIクライアントを共用して澪の局面設定と定跡を検査する。"""
import games
import os
import unittest
import sys
sys.path.insert(0,str(games.base/'hayate/tests'))
os.environ.setdefault('ENGINE',str(games.home/'Mio'))
import usi
from proofs import Proofs

class Mio(usi.Session):
    """一般のGUIとのやり取りを模擬する。"""
    def test_sequence(self):
        """無効な入力で直前の局面が壊れないことを確認する。"""
        # why: GUIが局面を再送するときに一部の着手だけが残ると反則の原因になる。
        self.assertIn('id name Mio 1.0',self.ident)
        self.send('position startpos moves 7g7f','go nodes 1400 searchmoves 8c8d')
        result=self.read('bestmove')
        self.assertEqual(result[-1],'bestmove 8c8d')
        self.assertLessEqual(int(result[-2].split('nodes ')[1].split()[0]),1400)
        for bad in ['startpos moves 7g7f 7g7f','sfen 9/9/9/9/9/9/9/9/9 b - 1']:
            self.send('position '+bad,'go depth 2 searchmoves 3c3d')
            self.assertIn('invalid',self.read('info string')[-1])
            self.assertEqual(self.read('bestmove')[-1],'bestmove 3c3d')

    def test_book_lines(self):
        """分岐ごとの着手を独立に最後まで調べる。"""
        # why: 実際の対局では定跡の全局面を通るとは限らない。
        keys=set()
        for line in (games.home/'src/routes.inc').read_text().splitlines():
            pos=games.match.Position()
            for m in line.strip('",').split():
                keys.add(pos.key())
                pos=pos.play(m)
        print('定跡',len(keys),'局面')

if __name__=='__main__':
    unittest.main()
