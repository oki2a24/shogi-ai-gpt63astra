"""不詰の応答だけを抽出し、独立実装で全王手への反証を探索する。"""
import os
import time
import collections
import contest
import refutations

def test_refute():
    """独立審判が連続王手の消滅を確認した問題と時間内に確認できなかった問題を分ける。"""
    # why: 長手数を解けなかったというだけで不詰の証明にはならない。
    os.environ['ENGINE']=str(contest.here/'Toki')
    session=refutations.usi.Session()
    session.setUp()
    totals=collections.Counter()
    try:
        for n,sfen in enumerate((contest.base/'minamo/tests/endgames.sfen').read_text().splitlines(),1):
            session.send('position sfen '+sfen,'go mate 165')
            answer=session.read('checkmate')[-1].split()[1]
            if answer!='nomate':
                totals['時間切れ' if answer=='timeout' else '詰み回答']+=1
                continue
            pos=contest.ref.Position(sfen)
            deadline=time.monotonic()+1.5
            resolved=set()
            result='未確認'
            try:
                for depth in range(9):
                    if refutations.reject(pos,depth,deadline,resolved):
                        result='不詰確認'
                        break
            except TimeoutError:
                pass
            totals[result]+=1
            print(n,result,depth,len(resolved),flush=True)
    finally:
        session.tearDown()
    assert sum(totals.values())==60
    print(dict(totals))

if __name__=='__main__':test_refute()
