"""対局ごとに条件と先後の組合せを確認し、表に使う数を再計算する。"""
from collections import Counter
from pathlib import Path
import json
from series import main,extra,schedule
import arena

def check():
    """設定の取り違えを防ぎ、時間超過した側や手数上限も別掲する。"""
    # why: 特定の組だけの欠落や追試の混入でも、順位が入れ替わる場合がある。
    total=Counter()
    counts=Counter()
    files=set()
    for engine in main+extra:
        rows=[]
        for label,start,n,ms,book in schedule(engine):
            path=Path('results',f'final-{engine.lower()}-{label}.jsonl')
            files.add(path)
            games=[json.loads(s) for s in path.read_text().splitlines()]
            assert [(g['index'],g['candidate']) for g in games]==[(i,s) for i in range(start,start+n) for s in (0,1)]
            for g in games:
                assert (g['ms'],g['book'],g['overhead'])==(ms,book,110)
                assert g['opening']==arena.starts[g['index']]
                counts[g['reason']]+=1
                if g['reason']!='no_moves':
                    print('例外',engine,label,g['index'],g['candidate'],g['winner'],g['reason'],len(g['moves']),g['moves'][-1])
            rows.extend(games)
        def tally(g):
            if g['winner'] is None:return g['reason']
            return '勝' if g['winner']==g['candidate'] else '敗'
        overall=Counter(map(tally,rows))
        total.update(overall)
        by_side=[dict(Counter(tally(g) for g in rows if g['candidate']==s)) for s in (0,1)]
        print(engine,len(rows),dict(overall),by_side)
    assert set(Path('results').glob('final-*.jsonl'))==files
    assert sum(total.values())==220
    print('合計',dict(total),dict(counts))

if __name__=='__main__':
    check()
