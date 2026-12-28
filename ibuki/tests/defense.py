"""暁が王手を受ける直前から、実戦手と伊吹の選択を同一節点数で比較する。"""
from bench import ROOT,old
from referee import Position
import os
import sys
sys.path.insert(0,str(ROOT.parent/'hayate/tests'))
import usi

def query(moves,forced=None):
    """定跡・持ち時間によるばらつきを避け、候補ごとに置換表を空にする。"""
    session=usi.Session()
    session.setUp()
    try:
        cmd='go nodes 300000'+(' searchmoves '+forced if forced else '')
        session.send('position startpos moves '+' '.join(moves),cmd)
        reply=session.read('bestmove',10)
        best=reply[-1].split()[1]
        info=reply[-2].split()
        assert not forced or best==forced
        pos=Position()
        pv=info[info.index('pv')+1:]
        assert pv[0]==best
        for m in moves+pv:
            pos=pos.play(m)
        print('指定',forced or '全候補','深さ',info[2],*info[3:6],'最終完了節点',info[7],*pv)
        return best
    finally:
        session.tearDown()

if __name__=='__main__':
    # why: 実戦の詰み手順が成立しても、その手前の静かな手が敗着とは限らない。
    for filename in sys.argv[1:]:
        os.environ['ENGINE']=filename
        for i,c,ply in [(31,0,117),(43,1,178)]:
            moves=old(i,c)
            print(filename,'開始番号',i,'第',ply,'手')
            before=moves[:ply-1]
            choice=query(before)
            query(before,moves[ply-1])
            if choice!=moves[ply-1]:
                query(before,choice)
