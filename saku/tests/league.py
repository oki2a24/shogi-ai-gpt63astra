"""提出用の条件を先に決め、定跡を片側だけ使用する補足試験を分離する。"""
import itertools
import json
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import sys
import events

leaders=['Nagi','Hibiki','Ibuki','Akatsuki','Mio']
others=['Hayate','Minamo','Kohaku']
overhead=120

def panel():
    """タグ、相手、開始、組数、時間、朔と相手の定跡を返す。"""
    for name in leaders+others:
        yield 'new',name,124,12 if name in leaders+['Hayate'] else 4,240,False,False
    for name in leaders[:2]:
        yield 'long',name,98,2,850,True,True
    for ms,offset in [(240,136),(350,96)]:
        for use in (False,True):
            for name in leaders:
                yield str(ms)+('on' if use else 'off'),name,offset,2,ms,use,use
    for name in leaders[:2]:
        for ours in (False,True):
            yield 'ours' if ours else 'theirs',name,96,2,350,ours,not ours

def path(config):
    """定跡条件を非対称にした試合を別名で保存する。"""
    label,name,_,_,_,a,b=config
    prefix='main' if a==b else 'book'
    return Path('results',f'{prefix}-{name.lower()}-{label}.jsonl')

def roundtrip(config,number):
    """1局の前後で両プロセスを作り直し、同じ条件の審判を使う。"""
    _,name,start,n,ms,ours,theirs=config
    index=start+number//2
    side=number%2
    with events.match.engine(events.home/'Saku',ms,ours,overhead) as a, \
         events.match.engine(events.root/name.lower()/name,ms,theirs,overhead) as b:
        game=events.match.play_game([b,a] if side else [a,b],events.match.STARTS[index],ms,256)
    game.update(index=index,candidate=side,book=ours,opponent_book=theirs,overhead=overhead)
    return game

def launch(jobs):
    """結果は各ファイルで開始番号、先後の順に出力する。"""
    configs=list(panel())
    assert not any(path(c).exists() for c in configs),'出力先に既存の結果があります'
    with ThreadPoolExecutor(max_workers=jobs) as pool:
        waiting={c:[] for c in configs}
        for i in range(24):
            for c in configs:
                if c[0]=='new' and i<2*c[3]:waiting[c].append(pool.submit(roundtrip,c,i))
        for c in configs:
            if c[0]!='new':
                waiting[c]=[pool.submit(roundtrip,c,i) for i in range(2*c[3])]
        def record(c):
            with path(c).open('x') as out:
                for future in waiting[c]:
                    print(json.dumps(future.result()),file=out,flush=True)
            print(path(c),flush=True)
        with ThreadPoolExecutor(max_workers=len(configs)) as writers:
            list(writers.map(record,configs))

def verify():
    """先後の重複、未決着、試験ごとの定跡設定を検査する。"""
    # why: 同じ先後を2局保存したり片側だけ定跡を許した局を混ぜると順位が変わる。
    allgames=Counter()
    reasons=Counter()
    totals={k:Counter() for k in leaders+others}
    for c in panel():
        rows=list(map(json.loads,path(c).read_text().splitlines()))
        tag,name,offset,n,ms,a,b=c
        assert [(g['index'],g['candidate']) for g in rows]==list(itertools.product(range(offset,offset+n),[0,1]))
        for g in rows:
            assert (g['ms'],g['overhead'],g['book'],g['opponent_book'])==(ms,overhead,a,b)
            if a!=b:continue
            status=g['reason'] if g['winner']==None else ('勝' if g['candidate']==g['winner'] else '敗')
            allgames[status]+=1
            totals[name][status]+=1
            reasons[g['reason']]+=1
            if g['reason']!='no_moves':
                print('特記',name,tag,g['index'],g['candidate'],g['winner'],g['reason'],len(g['moves']),g['moves'][-1:])
    assert sum(allgames.values())==248
    for key,ctr in totals.items():print(key,dict(ctr))
    print('全体',dict(allgames),dict(reasons))

def test_plan():
    """開始番号と試合数を起動前に検証する。"""
    # why: 対局後の都合のよい試合追加を避け、時間配分を先に決定する。
    events.test_starts()
    configs=list(panel())
    assert len(configs)==len(set(map(path,configs)))
    assert sum(2*n for _,_,_,n,_,a,b in configs if a==b)==248
    assert sum(2*n for _,_,_,n,_,a,b in configs if a!=b)==16
    for _,_,i,n,_,_,_ in configs:assert i+n<=len(events.match.STARTS)
    print('順位用248局、片側定跡16局')

if __name__=='__main__':
    if sys.argv[1]=='play':launch(int(sys.argv[2]))
    elif sys.argv[1]=='verify':verify()
    else:test_plan()
