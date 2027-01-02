"""交代順に固定節点を測り、探索結果の完全一致と速度を検査する。"""
from pathlib import Path
from statistics import median
import json
import subprocess
import sys

root = Path(__file__).resolve().parents[3]
work = Path(sys.argv[1]).resolve()
data = root/'research/2026-12-31/matches/openings.jsonl'
positions = [r['opening'] for r in map(json.loads, data.read_text().splitlines())
             if 258 <= r['index'] <= 273]
assert len(positions) == 16
variants = ['base', 'A', 'B', 'AB']
times = {name: [] for name in variants}
reference = None
for turn in range(4):
    for name in variants[turn:] + variants[:turn]:
        result = subprocess.check_output([work/name/'saku/build/measure', '60000'],
                                         text=True, input='\n'.join(positions)+'\n')
        rows = [line.split() for line in result.splitlines()]
        # why: 候補選択の同点順や更新された履歴の読み落としを検出する。
        answers = [row[2:] for row in rows]
        if reference is None:
            reference = answers
        if len(rows) != 16 or answers != reference:
            raise ValueError(f'探索結果不一致 {turn} {name}')
        times[name].append(sum(float(row[0]) for row in rows))
        for index, row in enumerate(rows, 258):
            print(turn, name, index, *row)
for name, totals in times.items():
    wins = sum(a < b for a, b in zip(totals, times['base']))
    ratio = median(totals)/median(times['base'])
    print(name, totals, median(totals), wins, ratio, wins >= 3 and ratio <= .99, file=sys.stderr)
