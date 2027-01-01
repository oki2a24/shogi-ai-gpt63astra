"""独立に初期化した朔1.0と候補順の有効・無効を50局面単位で比較する。"""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import subprocess

import holdout
import probe
import sample
import table

BUDGETS = ((160000, None), (640000, None))
WEIGHTS = table.fit(table.training())


def _sequence(original, pos, enabled):
    """先頭から最大の点を選び、空いた場所に未選択の先頭を移す順を再計算する。"""
    moves = [m for m, _ in original]
    values = {m: n for m, n in original}
    if enabled:
        for m in moves:
            values[m] += WEIGHTS[table.feature(pos, m)]
    for i in range(len(moves)):
        j = max(range(i, len(moves)), key=lambda k: values[moves[k]])
        moves[i], moves[j] = moves[j], moves[i]
    return moves


def compare(row, off, on):
    """基準値、初期の合法手、各候補の元の点数と実際に読んだ順を照合する。"""
    if off['result'] != row['160000'] or off['original'] != on['original']:
        raise ValueError('無効時の出力または元の点数が不一致')
    pos, _ = sample.replay(row['history'].split())
    legal = sorted(m for m, _ in pos.options())
    if sorted(m for m, _ in off['original']) != legal:
        raise ValueError('根の合法手が不一致')
    result = dict(row)
    for key, trace in [('off', off), ('on', on)]:
        probe.validate(trace['result'], pos, 160000)
        expected = _sequence(trace['original'], pos, key == 'on')
        if trace['moves'] != expected:
            raise ValueError('根の候補順が不一致')
        rank = expected.index(row['640000']['move']) + 1
        result[key] = dict(rank=rank, spent=trace['spent'], rechecks=trace['rechecks'],
                           raises=trace['raises'])
    result['candidate'] = on['result']
    return result


def measure(work, index, verify):
    """所定の組の基準探索を再開し、2本の計測器の結果を同じ履歴で比較する。"""
    data = (work / 'plan.jsonl').read_bytes()
    if sha256(data).hexdigest() != '2bfbefd300c642d5290a78366ffe75723532a37deb9a75ca9a1195b5e02d0112':
        raise ValueError('検査集合が不一致')
    part = list(map(json.loads, data.splitlines()[50*index:50*(index+1)]))
    folder = work / 'reference'
    folder.mkdir(exist_ok=True)
    path = folder / f'{index}.jsonl'
    if verify:
        probe.audit(path, part, BUDGETS)
    else:
        probe.run(path, part, BUDGETS)
    rows = probe.load(path, part, BUDGETS)
    histories = ''.join(row['history']+'\n' for row in rows)
    traces = []
    for mode in ('off', 'on'):
        raw = subprocess.check_output([work / mode], input=histories, text=True, timeout=100)
        traces.append([json.loads(line) for line in raw.splitlines()])
    return [compare(*values) for values in zip(rows, *traces, strict=True)]


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('work', type=Path)
    parser.add_argument('index', type=int, choices=range(8))
    parser.add_argument('--verify', action='store_true')
    args = parser.parse_args()
    for row in measure(args.work, args.index, args.verify):
        print(json.dumps(row, separators=(',', ':')))
