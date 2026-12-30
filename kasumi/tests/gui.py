"""疾風の独立したプロトコル試験で霞を検査する。"""
from pathlib import Path
import os
import sys
import unittest
root=Path(os.environ.get('ROOT',Path.cwd().parent))
sys.path.insert(0,str(root/'hayate/tests'))
os.environ['ENGINE']=str(Path('Kasumi').resolve())
import usi

class GUI(usi.Session):
    """エンジン名と初手以外の共通契約を検査する。"""

    def test_sequence(self):
        """無効な手順の入力後も直前の有効な局面を維持する。"""
        # why: 不正な局面の途中までを採用すると次の手番を誤る。
        self.assertIn('id name Kasumi 1.0',self.ident)
        self.send('position startpos moves 7g7f','position startpos moves 2g2f 2g2f','go nodes 1200 searchmoves 8c8d')
        self.assertIn('invalid',self.read('info string')[-1])
        lines=self.read('bestmove')
        self.assertEqual(lines[-1],'bestmove 8c8d')
        self.assertLessEqual(int(lines[-2].split(' nodes ')[1].split()[0]),1200)

    def test_book(self):
        """霞の初手と候補制限を確認する。"""
        # why: 内蔵定跡が候補制限より優先されると解析で別の手を返す。
        self.send('position startpos','go byoyomi 500')
        self.assertEqual(self.read('bestmove')[-1],'bestmove 2g2f')
        self.send('go movetime 150 searchmoves 7g7f')
        self.assertEqual(self.read('bestmove')[-1],'bestmove 7g7f')

if __name__=='__main__':
    unittest.main()
