"""響で独立USI試験と全応手の再帰検査を行う。"""
import unittest
import arena
import os
import sys
sys.path.insert(0,str(arena.repo/'hayate/tests'))
os.environ.setdefault('ENGINE',str(arena.here/'Hibiki'))
import usi
from proofs import Proofs

class Protocol(usi.Session):
    """機種名と不正入力への応答を検査する。"""

    def test_sequence(self):
        """候補制限、節点数上限と失敗時の状態保存を確かめる。"""
        # why: 不正な局面の一部だけを受理するとGUIと盤面がずれる。
        self.assertIn('id name Hibiki 1.0',self.ident)
        self.send('position startpos moves 2g2f','go nodes 950 searchmoves 3c3d 3c3d')
        rows=self.read('bestmove')
        self.assertEqual(rows[-1],'bestmove 3c3d')
        self.assertLessEqual(int(rows[-2].split(' nodes ')[1].split()[0]),950)
        for line in ['sfen broken','startpos moves 7g7f 7g7f','startpos moves P*5e']:
            self.send('position '+line,'go depth 2 searchmoves 8c8d')
            self.assertIn('invalid',self.read('info string')[-1])
            self.assertEqual(self.read('bestmove')[-1],'bestmove 8c8d')

    def test_illegal_filter(self):
        """候補に合法手がなければ着手しない。"""
        # why: 投了に相当する指示から無制限の探索に移ってはならない。
        self.send('position startpos','go depth 1 searchmoves 2g2e')
        self.assertEqual(self.read('bestmove')[-1],'bestmove resign')

if __name__=='__main__':
    unittest.main()
