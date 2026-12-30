"""鴇の提出版を全9本と先後交替で比較し、条件ごとに新規ファイルへ保存する。"""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import collections
import sys
import json
import contest

r=contest.ref
names=['Saku','Nagi','Hibiki','Ibuki','Akatsuki','Mio','Hayate','Minamo','Kohaku']
margin=130

def plan():
    """時間がかかる組を先に投入して各組内は同じ設定にする。"""
    for name in names[:2]:
        yield name,'long',98,4 if name=='Saku' else 2,780,True
    for name in names:
        yield name,'new',138,4 if name in names[-2:] else 12,235,False
    for name in names[:3]:
        for use in [False,True]:
            yield name,'on' if use else 'off',96,2,350,use

def path(spec):
    """条件名と対戦相手で保存先を定める。"""
    return Path('results',f'final-{spec[0].lower()}-{spec[1]}.jsonl')

def game(spec,i):
    """同じ開始手順で2局行い、局間で両方の探索状態を破棄する。"""
    name,tag,start,pairs,ms,book=spec
    n=start+i//2
    with r.engine(contest.here/'Toki',ms,book,margin) as a, r.engine(contest.base/name.lower()/name,ms,book,margin) as b:
        result=r.play_game((b,a) if i%2 else (a,b),r.STARTS[n],ms,256)
    result.update(candidate=i%2,index=n,overhead=margin,book=book)
    return result

def test_plan():
    """9本すべてに対し対称な条件で実施する。"""
    # why: 少数の追加試合が順位に影響するため、開始前に範囲を決める。
    assert len(set(map(path,plan())))==17
    assert sum(s[3]*2 for s in plan())==220
    assert all(s[2]+s[3]<=len(r.STARTS) and s[4]>margin for s in plan())
    assert set(s[0] for s in plan())==set(names)
    print('提出試験 17条件 220局')

def run(workers):
    """複数局を並列実行し、記録は開始番号と先後の順にそろえる。"""
    specs=list(plan())
    if any(path(s).exists() for s in specs):raise FileExistsError('記録済み')
    with ThreadPoolExecutor(workers) as pool:
        futures={s:[] for s in specs}
        for i in range(24):
            for s in specs:
                if i<s[3]*2:futures[s].append(pool.submit(game,s,i))
        def save(s):
            with path(s).open('x') as f:
                for future in futures[s]:
                    print(json.dumps(future.result()),file=f,flush=True)
            print(path(s),flush=True)
        with ThreadPoolExecutor(len(specs)) as writers:
            list(writers.map(save,specs))

def verify():
    """照合済みの開始手順、時計、先後、定跡の設定と対局ごとの終局理由を調べる。"""
    # why: 時間切れや手数上限が通常の決着と混ざらないようにする。
    total=collections.Counter()
    reasons=collections.Counter()
    for name in names:
        local=collections.Counter()
        for s in plan():
            if s[0]!=name:continue
            games=list(map(json.loads,path(s).read_text().splitlines()))
            assert len(games)==2*s[3]
            for i,g in enumerate(games):
                n=s[2]+i//2
                assert (g['candidate'],g['index'],g['opening'])==(i%2,n,r.STARTS[n])
                assert (g['ms'],g['book'],g['overhead'])==(s[4],s[5],margin)
                key=g['reason'] if g['winner']==None else ('勝' if g['candidate']==g['winner'] else '敗')
                local[key]+=1
                reasons[g['reason']]+=1
                if g['reason']!='no_moves':print('特記',path(s),n,i%2,g['reason'],key,len(g['moves']))
        total+=local
        print(name,dict(local))
    print('全体',dict(total),dict(reasons))
    assert sum(total.values())==220

if __name__=='__main__':
    test_plan()
    if sys.argv[1]=='play':run(int(sys.argv[2]))
    if sys.argv[1]=='verify':verify()
