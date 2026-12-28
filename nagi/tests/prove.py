"""開始61の攻めを再発見する。生成時のみ凪の詰み探索を使い独立検証へ渡す。"""
from witness import inputs,verify,ROOT
from defense import usi
import json
import os

def construct(client,seq,root):
    """玉を逃がす手・王手駒を取る手を選び、残りの王手の枝を凪で埋める。"""
    memo={}
    def defend(pos,path,pv=()):
        """後手の合法手全てについて先手の応手を記録する。"""
        key=pos.key()
        if key in memo:
            return memo[key]
        branch={}
        for m,reply in pos.options():
            branch[m]=attack(reply,path+[m],pv[1:] if pv and pv[0]==m else ())
        memo[key]=branch
        return branch
    def attack(pos,path,pv):
        """先手の応手を一つ選ぶ。王手をかけ直さずに受ける場合もある。"""
        if not pv:
            if pos.checked() and len(path)==1:
                pv=['8i7h']
            elif pos.checked() and len(path)==3:
                pv=[{'6i':'6h6i','7i':'7h7i','8i':'7h8i'}[path[-1][2:]]]
            elif pos.checked() and len(path)==5:
                pv=['7i8h']
            else:
                client.send('position startpos moves '+' '.join(seq+path),'go mate 600')
                pv=client.read('checkmate',4)[-1].split()[1:]
                assert pv[0] not in ('timeout','nomate'),(path,pv)
        move=pv[0]
        return [move,defend(pos.play(move),path+[move],pv[1:])]
    return defend(root,[])

if __name__=='__main__':
    os.environ.setdefault('ENGINE',str(ROOT/'Nagi'))
    seq,p,keys=inputs()
    c=usi.Session()
    c.setUp()
    try:
        tree=construct(c,seq,p)
        verify(p,tree,keys)
        print(json.dumps(tree,sort_keys=True,separators=(',',':')))
    finally:
        c.tearDown()
