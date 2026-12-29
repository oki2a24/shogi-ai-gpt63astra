"""別実装の全合法手列挙で連続王手が続かないことを確認する補足試験。"""
from collections import Counter
from pathlib import Path
import sys
import time
import os
import events
sys.path.insert(0,str(events.root/'hayate/tests'))
import usi

def reject(pos,level,until,save):
    """各王手に対し王手の尽きる応手を一つずつ選んだ場合だけ成功とする。"""
    # why: 手数上限や時間切れそのものを不詰の根拠にしない。
    if time.monotonic()>until:raise TimeoutError()
    key=pos.key()
    if key in save:return True
    for _,after in pos.options():
        if not after.checked():continue
        if not level:return False
        if not any(reject(child,level-1,until,save) for _,child in after.options()):return False
    save.add(key)
    return True

def test_refutations():
    """不詰の再回答だけを検算し、確認に至らなかったものを区別する。"""
    # why: 詰める側の成功手順を再生する試験だけでは、誤った不詰回答が検出できない。
    os.environ['ENGINE']=str(events.home/'Saku')
    client=usi.Session()
    client.setUp()
    try:
        totals=Counter()
        for i,sfen in enumerate((events.root/'minamo/tests/endgames.sfen').read_text().splitlines(),1):
            client.send('position sfen '+sfen,'go mate 165')
            answer=client.read('checkmate')[-1].split()[1]
            if answer!='nomate':
                totals['未解決' if answer=='timeout' else '詰み回答']+=1
                continue
            pos=events.match.Position(sfen)
            found=False
            store=set()
            end=time.monotonic()+.50
            try:
                for n in range(7):
                    if reject(pos,n,end,store):
                        found=True;break
            except TimeoutError:pass
            tag='不詰確認' if found else '不詰未確認'
            print(i,tag,n,len(store),flush=True)
            totals[tag]+=1
        print(dict(totals))
    finally:client.tearDown()

if __name__=='__main__':test_refutations()
