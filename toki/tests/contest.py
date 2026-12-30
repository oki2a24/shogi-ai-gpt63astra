"""比較局面を各世代の独立審判に登録し、過去の成績を棋譜から検算する。"""
import collections
import json
import os
from pathlib import Path
import re
import sys

here = Path(__file__).resolve().parents[1]
base = Path(os.getenv('BASE', here.parent))
sys.path.insert(0, str(base/'saku/tests'))
import events
ref = events.match
events.compare.ROOT = here
extra = (here/'tests/starts.txt').read_text().splitlines()
ref.STARTS = events.audit.STARTS = ref.STARTS + tuple(extra)

def test_starts():
    """新規局面が過去の手順と重複せず、合法的に再生できることを検証する。"""
    # why: 手順だけが違う同一局面を別の戦型として数えない。
    seen = set()
    assert len(extra)==12 and len(ref.STARTS)==150
    for n, line in enumerate(ref.STARTS):
        p=ref.Position()
        for word in line.split():
            p=p.play(word)
        if n>=138:
            assert p.key() not in seen and not p.lost(),n
        seen.add(p.key())
    print('新規12局面の再生・重複検査に合格')

def table():
    """順位表の全リンクをたどって棋譜の左側の勝敗、千日手、手数上限を数える。"""
    # why: 別条件での追試や調整局が加算されると順位が変わり得る。
    report=(base/'README.md').read_text()
    names=re.findall(r'^\| \d+ \| \[([^ ]+) ',report,re.M)
    tally=collections.Counter(dict.fromkeys(names,0))
    total=0
    pairs=set()
    for row in report.splitlines():
        if not row.startswith('| ') or ' 対 ' not in row: continue
        cell=list(map(str.strip,row.split('|')))
        a,b=cell[1].split(' 対 ')
        cnt=[0]*4
        for link in re.findall(r'\]\(([^)]+\.jsonl)\)',cell[6]):
            for line in (base/link).read_text().splitlines():
                data=json.loads(line)
                w=data['winner']
                k=int(w!=data['candidate']) if w!=None else {'limit':3,'draw':2}[data['reason']]
                cnt[k]+=1
        assert cnt==list(map(int,cell[2:6])),(a,b,cnt)
        pair=frozenset([a,b])
        assert pair not in pairs and a in names and b in names
        pairs.add(pair)
        total+=sum(cnt)
        if cnt[0]!=cnt[1]:tally[a if cnt[0]>cnt[1] else b]+=1
    print(len(pairs),'組',total,'局',tally)
    assert len(pairs)*2==len(names)*(len(names)-1)
    assert list(tally.values())==sorted(tally.values(),reverse=True)

if __name__=='__main__':
    task=sys.argv.pop(1)
    if task=='compare': events.compare.verify(sys.argv[1:])
    else: {'test':test_starts,'rank':table,'audit':events.audit.main,'play':ref.main}[task]()
