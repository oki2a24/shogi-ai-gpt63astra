"""実戦の序中終盤から固定した局面で主変化の合法性と探索速度を測る。"""
import json
from pathlib import Path
import statistics
import subprocess
import sys
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT.parent/'minamo/tests'))
from referee import Position

def old(index,side):
    """暁の引き継ぎで挙がった敗戦を途中再生するため全手を取り出す。"""
    for row in (ROOT.parent/'akatsuki/results/final-hayate-300.jsonl').read_text().splitlines():
        g=json.loads(row)
        if (g['index'],g['candidate'])==(index,side):
            return g['opening'].split()+[item[0] for item in g['moves'][:-1]]
    raise ValueError(index)

def run(exe,budget):
    """読み筋を独立に再生し、実時間とプロセスのCPU時間を合計する。"""
    # why: バグによる読み筋の短縮を高速化と誤認しない。
    seq=[[]]+[old(31,0)[:i] for i in (20,54,82,106)]+[old(43,1)[:i] for i in (37,93,149)]
    data=''.join(' '.join(m)+'\n' for m in seq)
    lines=subprocess.check_output([exe,budget],input=data,text=True).splitlines()
    assert len(lines)==len(seq)
    seconds=cpu=nodes=0
    fingerprint=[]
    for start,line in zip(seq,lines):
        t,u,n,d,s,*pv=line.split()
        p=Position()
        assert pv and 0<int(n)<=int(budget)
        for m in start+pv:
            p=p.play(m)
        seconds+=float(t)
        cpu+=float(u)
        nodes+=int(n)
        fingerprint.append((n,d,s,pv))
        print(len(start),'手時点',line)
    print(exe,'節点',nodes,'毎秒',round(nodes/seconds),'CPU秒当たり',round(nodes/cpu))
    return nodes/seconds,nodes/cpu,fingerprint

if __name__=='__main__':
    budget=sys.argv[1]
    scores={e:[] for e in sys.argv[2:]}
    ref=None
    for cycle in range(3):
        for e in scores:
            wall,cpu,fp=run(e,budget)
            if ref is None: ref=fp
            assert fp==ref
            scores[e].append((wall,cpu))
    for e,runs in scores.items():
        print(e,'中央値 実時間とCPU時間',*[round(statistics.median(v)) for v in zip(*runs)])
