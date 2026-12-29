"""前回の横歩取りの分岐で、探索履歴が朔の読みを変えるか調べる。"""
import os
import sys
import events
sys.path.insert(0,str(events.root/'hayate/tests'))
import usi

def test_history():
    """同じ局面を初期化直後と手順途中からの二通りで読む。"""
    # why: 局面が同じでも置換表や応手履歴があると選択が変わり得る。
    os.environ['ENGINE']=str(events.home/'Saku')
    prefix=events.match.STARTS[117].split()
    tail='3c8h+ 7h8h B*4d 2f2d'.split()
    for cap in (80000,600000):
        for warm in (False,True):
            for forced in ('P*2c','P*2h',''):
                dialog=usi.Session()
                dialog.setUp()
                try:
                    dialog.send('setoption name UseBook value false','setoption name USI_Hash value 64',
                                'usinewgame','isready')
                    dialog.read('readyok')
                    for length in ([0,2,4] if warm else [4]):
                        line=prefix+tail[:length]
                        only=(' searchmoves '+forced) if length==4 and forced else ''
                        dialog.send('position startpos moves '+' '.join(line),'go nodes '+str(cap)+only)
                        answer=dialog.read('bestmove',12)
                        pv=answer[-2].split(' pv ')[1].split()
                        assert answer[-1].split()[1]==pv[0]
                        state=events.match.Position()
                        for m in line+pv:state=state.play(m)
                        if length==4:
                            assert not forced or pv[0]==forced
                            values=answer[-2].split()
                            print(cap,'継続' if warm else '初期',forced or '全候補',values[2],
                                  answer[-2].split(' score ')[1])
                finally:dialog.tearDown()

if __name__=='__main__':test_history()
