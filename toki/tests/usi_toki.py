"""独立したUSI試験に鴇固有の識別情報と探索上限の検査を加える。"""
import os
import sys
import unittest
import contest
sys.path.insert(0,str(contest.base/'hayate/tests'))
os.environ.setdefault('ENGINE',str(contest.here/'Toki'))
import usi
from proofs import Proofs

class Toki(usi.Session):
    """USI標準入力だけを使って状態の遷移を調べる。"""

    def test_sequence(self):
        """候補制限と不正な局面の拒否を検査する。"""
        # why: 途中まで適用された不正入力による手番のずれを防ぐ。
        self.assertIn('id name Toki 1.0',self.ident)
        self.send('position startpos moves 2g2f','go nodes 1500 searchmoves 8c8d')
        rows=self.read('bestmove')
        self.assertEqual(rows[-1],'bestmove 8c8d')
        self.assertLessEqual(int(rows[-2].split(' nodes ')[1].split()[0]),1500)
        self.send('position startpos moves 7g7f 3c3d 7g7f','go depth 2 searchmoves 3c3d')
        self.assertIn('invalid',self.read('info string')[-1])
        self.assertEqual(self.read('bestmove')[-1],'bestmove 3c3d')
        self.send('go depth 2 searchmoves 7g7f')
        self.assertEqual(self.read('bestmove')[-1],'bestmove resign')

if __name__=='__main__':unittest.main()
