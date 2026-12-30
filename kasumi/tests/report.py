"""提出棋譜と試験計画を突き合わせて先後・終了理由を集計する。"""
import collections
import json
import league
from pathlib import Path
import statistics

pending=set(league.schedule())
for name in league.names:
    games=[]
    for f in sorted(Path('results').glob('final-'+name.lower()+'-*.jsonl')):
        part=list(map(json.loads,open(f)))
        for g in part:
            n=g['index']
            assert g['opening']==league.starts[n] and g['overhead']==130
            pending.remove((name,f.stem.split('-')[-1],n,g['candidate'],g['ms'],g['book']))
        games+=part
        print(f.stem,len(part),sum(g['winner']==g['candidate'] for g in part))
    if games:
        outcome=collections.Counter(('D' if g['winner'] is None else 'W' if g['winner']==g['candidate'] else 'L',g['reason']) for g in games)
        print(name,len(games),outcome)
        for side in [0,1]:
            responses=[(t,d) for g in games for i,(m,t,d) in enumerate(g['moves']) if (len(g['opening'].split())+i+g['candidate'])%2==side]
            print(side,len(responses),round(statistics.mean(d for t,d in responses),3),max(t for t,d in responses))
assert not pending,len(pending)
