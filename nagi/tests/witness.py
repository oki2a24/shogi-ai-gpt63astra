"""過去の開始61、150手目からの全合法手について詰みまでの応手木を検査する。"""
from league import ROOT,match
import json

def inputs():
    """独立した実戦の棋譜と、それを再生した局面を返す。"""
    records=(ROOT.parent/'ibuki/results/final-hayate-300.jsonl').read_text().splitlines()
    g=next(g for g in map(json.loads,records) if (g['index'],g['candidate'])==(61,1))
    moves=g['opening'].split()+[m[0] for m in g['moves'][:-1]]
    pos=match.Position()
    keys={pos.key()}
    for m in moves[:149]:
        pos=pos.play(m)
        keys.add(pos.key())
    return moves[:149],pos,keys

def verify(pos,tree,seen):
    """先手の選択は1手、後手の枝は全合法手と一致することを再帰検査する。"""
    # why: 後手に王手でしのぐ手があれば、その先の応手も含めて検証が必要。
    if pos.turn==0:
        assert isinstance(tree,list) and len(tree)==2
        choices=[(tree[0],pos.play(tree[0]),tree[1])]
    else:
        options=dict(pos.options())
        assert not pos.declare() and isinstance(tree,dict) and set(tree)==set(options)
        if not options:
            assert pos.checked()
            return 0,1
        choices=[(m,p,tree[m]) for m,p in options.items()]
    length=count=0
    for m,p,t in choices:
        assert p.key() not in seen
        d,n=verify(p,t,seen|{p.key()})
        length=max(length,d+1)
        count+=n
    return length,count

def test_witness():
    """凪を起動せず、保存済みの手順のみで先手勝ちを検算する。"""
    # why: 探索の評価値や代表の読み筋が変わっても結論を再確認できるようにする。
    name=ROOT/'results/witness.json'
    assert name.exists(),'応手木が未作成'
    tree=json.loads(name.read_text())
    _,p,keys=inputs()
    depth,count=verify(p,tree,keys)
    print('開始61の150手目',len(tree),'候補、詰みの終点',count,'通り、後手の初手を含め',depth,'手以内')
if __name__=='__main__':
    test_witness()
