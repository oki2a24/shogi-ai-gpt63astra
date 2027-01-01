"""朔の大標本を組ごとに独立して測定・再開・照合する。"""
import argparse
from concurrent.futures import ProcessPoolExecutor
from hashlib import sha256
import json
from pathlib import Path
import time

import deep
import probe

PLAN_SHA = '451b8801e1fa343a1abee382c72c2771df436e3f20564efe0296c59957d5a778'
STAGES = {'base': (200, probe.PILOT), 'deep': (50, deep.DEEP), 'pairs': (10, deep.PAIRS)}


def parts(folder, rows, size):
    """行の順序を保ち、組番号と対応する保存先を付ける。"""
    return [(folder / f'{i//size:02d}.jsonl', rows[i:i+size]) for i in range(0, len(rows), size)]


def _read(part, conditions):
    """一つの組の全行がそろい、履歴と主変化が合法なら返す。"""
    path, group = part
    rows = probe.load(path, group, conditions)
    if len(rows) != len(group):
        raise ValueError(f'未完了: {path} {len(rows)}/{len(group)}件')
    return rows


def complete(groups, conditions, jobs=1):
    """全組が完了したことを確認し、組番号順に結合する。"""
    if jobs == 1:
        return [row for part in groups for row in _read(part, conditions)]
    with ProcessPoolExecutor(jobs) as pool:
        return [row for rows in pool.map(_read, groups, [conditions]*len(groups)) for row in rows]


def plan(work, stage, jobs=1):
    """抽出済み全件と各段階の出力を照合してから次の対象を確定する。"""
    data = (work / 'plan.jsonl').read_bytes()
    if sha256(data).hexdigest() != PLAN_SHA:
        raise ValueError('大標本の抽出結果が不一致')
    rows = [json.loads(line) for line in data.splitlines()]
    if stage == 'base':
        return rows
    base = complete(parts(work / 'base', rows, STAGES['base'][0]), probe.PILOT, jobs)
    selected = deep.balanced(base, 1000)
    if len(selected) != 2000:
        raise ValueError('相違群または一致群が1,000件未満')
    if stage == 'deep':
        return selected
    results = complete(parts(work / 'deep', selected, STAGES['deep'][0]), deep.DEEP, jobs)
    return deep.changed(selected, results)


def _process(part, conditions, verify, cutoff):
    """1組ずつ別の朔を使い、投入期限後は新たな組を開始しない。"""
    path, rows = part
    start = time.monotonic()
    if cutoff is not None and time.time() >= cutoff:
        return f'{path.name} 未投入'
    if verify:
        result = f'{probe.audit(path, rows, conditions)}合法手'
    else:
        result = f'新規{probe.run(path, rows, conditions)}件'
    return f'{path.name} {result} {time.monotonic()-start:.3f}秒'


def main():
    """指定した組番号の範囲だけを測定または照合する。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('work', type=Path)
    parser.add_argument('stage', choices=STAGES)
    parser.add_argument('--start', type=int, default=0, help='開始組番号（0始まり）')
    parser.add_argument('--stop', type=int, help='終了組番号（含まない）')
    parser.add_argument('--jobs', type=int, default=1, help='同時に扱う組数')
    parser.add_argument('--cutoff', type=int, help='組の開始を打ち切るUNIX秒')
    parser.add_argument('--verify', action='store_true')
    args = parser.parse_args()
    if not 1 <= args.jobs <= 10:
        parser.error('同時に扱う組数は1〜10')
    start = time.monotonic()
    rows = plan(args.work, args.stage, args.jobs)
    folder = args.work / args.stage
    size, conditions = STAGES[args.stage]
    groups = parts(folder, rows, size)
    stop = args.stop if args.stop is not None else len(groups)
    if not 0 <= args.start < stop <= len(groups):
        parser.error(f'組の範囲は0以上{len(groups)}未満')
    print(f'全{len(rows)}件 {len(groups)}組、準備 {time.monotonic()-start:.3f}秒', flush=True)
    if not args.verify:
        folder.mkdir(exist_ok=True)
    with ProcessPoolExecutor(args.jobs) as pool:
        tasks = [pool.submit(_process, part, conditions, args.verify, args.cutoff)
                 for part in groups[args.start:stop]]
        for task in tasks:
            print(task.result(), flush=True)
    print(f'合計 {time.monotonic()-start:.3f}秒')


if __name__ == '__main__':
    main()
