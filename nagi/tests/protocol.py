"""汎用USI手順の検査と凪固有の表示名・棋譜・制限の検査。"""
import os
from pathlib import Path
import sys
import unittest
here=Path(__file__).resolve().parents[1]
os.environ.setdefault('ENGINE',str(here/'Nagi'))
sys.path[:0]=[str(here.parent/v/'tests') for v in ('hayate','minamo')]
import usi
from referee import Position

class Protocol(usi.Session):
    """既存クライアントから同一のUSI要求を送る。"""
    def test_sequence(self):
        """局面の読み直しに失敗しても直前の手番を維持する。"""
        # why: 途中の指し手でエラーになったとき、壊れた局面から読み始めないようにする。
        self.assertIn('id name Nagi 1.0',self.ident)
        self.send('position startpos moves 7g7f','go nodes 1900 searchmoves 8c8d')
        lines=self.read('bestmove')
        self.assertEqual(lines[-1].split()[1],'8c8d')
        pv=lines[-2].split()
        self.assertLessEqual(int(pv[pv.index('nodes')+1]),1900)
        for bad in ('startpos moves 7g7f 7g7f','sfen 9/9/9/9/9/9/9/9/9 b - 1'):
            self.send('position '+bad,'go depth 2 searchmoves 3c3d')
            self.assertIn('invalid',self.read('info string')[-1])
            self.assertEqual(self.read('bestmove')[-1].split()[1],'3c3d')

    def test_paths(self):
        """独立審判で定跡の全手順を再生する。"""
        # why: 分岐の途中で反則がある場合、初手だけの確認では検出できない。
        seen=set()
        for line in (here/'src/lines.inc').read_text().splitlines():
            pos=Position()
            for move in line.strip('",').split():
                seen.add(pos.key())
                pos=pos.play(move)
        self.assertGreater(len(seen),70)
        print('定跡',len(seen),'局面')
if __name__=='__main__':
    assert Path(os.environ['ENGINE']).is_file(),'USI実行ファイルが未実装'
    unittest.main()
