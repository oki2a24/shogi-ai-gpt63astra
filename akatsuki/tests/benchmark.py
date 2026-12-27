"""平手と疾風対水面の敗戦途中7局面で、固定節点の探索を再現する。"""
from pathlib import Path
import json
import statistics
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]


def measure(paths, rounds=3, nodes=400000):
    """版を交互に走らせ、全局面の読み筋とスコアが同じか比較する。"""
    # why: 枝刈りの変化で指し手を変えた場合と同じ探索の高速化を区別する。
    data = ROOT.parent/'hayate/results/final-minamo-300ms.jsonl'
    game = next(g for g in map(json.loads, data.read_text().splitlines())
                if g['candidate'] == 0 and g['index'] == 24)
    moves = game['opening'].split()+[m for m, *_ in game['moves']]
    text = ''.join(' '.join(moves[:n])+'\n' for n in (0, 21, 50, 65, 80, 100, 116, 124))
    rates = {p: [] for p in paths}
    baseline = None
    for _ in range(rounds):
        for p in paths:
            out = subprocess.check_output([p, str(nodes)], input=text, text=True).splitlines()
            if baseline is None:
                baseline = out[:-1]
                print(*baseline, sep='\n', flush=True)
            if out[:-1] != baseline:
                raise ValueError(f'{p} で探索結果が変化')
            rates[p].append(int(out[-1].split()[-2]))
            print(p, out[-1], flush=True)
    for p, values in rates.items():
        print(p, '中央値', statistics.median(values))


if __name__ == '__main__':
    measure(sys.argv[1:] or [ROOT/'build/bench-test'])
