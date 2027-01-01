"""朔1.0の相違群・一致群を深く読み、さらに手が割れた例の両候補を比較する。"""
import argparse
from collections import Counter
from hashlib import sha256
from pathlib import Path
import random
import time

import probe
import sample

DEEP = ((640000, None),)
PAIRS = ((640000, 'a'), (640000, 'b'), (1280000, None))
PILOT_SHA = 'f2b74d9736ec951b2aeccb0a83cce1f2ba47837c72865ff10bb48de07bf8aa44'


def select():
    """第1回の手順どおり相違75件と一致125件中の75件を交互に並べる。"""
    path = sample.HERE / 'results.jsonl'
    if sha256(path.read_bytes()).hexdigest() != PILOT_SHA:
        raise ValueError('初回の探索結果が引き継ぎと不一致')
    rows = probe.load(path, sample.draw())
    if len(rows) != 200 or sum(r['20000']['move'] != r['160000']['move'] for r in rows) != 75:
        raise ValueError('初回の群別件数と不一致')
    return balanced(rows, 75)


def balanced(rows, limit):
    """相違群と一致群から同数を採り、どちらの群も切り捨てる前に並べ替える。"""
    changed, same = [], []
    for r in rows:
        move20, a = r['20000']['move'], r['160000']['move']
        group = same if move20 == a else changed
        flags = list(r['flags'])
        if any(r[str(n)]['kind'] == 'incomplete' for n in probe.BUDGETS):
            flags.append('incomplete')
        group.append(dict(id=r['id'], ply=r['ply'], turn=r['turn'], history=r['history'],
                          flags=flags, group='same' if move20 == a else 'different',
                          move20=move20, a=a,
                          prior_mate=any(r[str(n)]['kind'] == 'mate' for n in probe.BUDGETS)))
    rng = random.Random(20261231)
    rng.shuffle(changed)
    rng.shuffle(same)
    return [r for pair in zip(changed[:limit], same[:limit]) for r in pair]


def comparisons(path, plan):
    """全局面を読み終えたら16万の手aと64万の手bが異なる例を取り出す。"""
    rows = probe.load(path, plan, DEEP)
    if len(rows) != len(plan):
        raise ValueError(f'64万節点が未完了: {len(rows)}/{len(plan)}')
    return changed(plan, rows)


def changed(plan, rows):
    """64万節点でも手が変わった局面だけを元の順番のまま候補比較に渡す。"""
    pairs = []
    for src, row in zip(plan, rows, strict=True):
        b = row['640000']
        if b['move'] != src['a']:
            flags = list(src.get('flags', []))
            if b['kind'] == 'incomplete':
                flags.append('incomplete')
            pairs.append(dict(src, b=b['move'], flags=flags,
                              prior_mate=src['prior_mate'] or b['kind'] == 'mate'))
    return pairs


def verdict(row):
    """手番視点で64万の手を優先する根拠、または見送り理由を返す。"""
    a, b, free = row['640000_a'], row['640000_b'], row['1280000']
    if row['flags']:
        return 'special'
    if row['prior_mate'] or any(r['kind'] != 'cp' for r in (a, b, free)):
        return 'mate'
    if free['move'] != row['b']:
        return 'back' if free['move'] == row['a'] else 'third'
    return 'priority' if b['score'] - a['score'] >= 150 else 'gap'


def main():
    """2段階を別ファイルに記録し、指定件数まで再開または照合する。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path, help='結果を置くディレクトリ')
    parser.add_argument('--pairs', action='store_true', help='候補別の比較に進む')
    parser.add_argument('--limit', type=int, help='この段階の累計局面数')
    parser.add_argument('--verify', action='store_true', help='保存結果の再現性を検査する')
    args = parser.parse_args()
    start = time.monotonic()
    plan = select()
    path = args.folder / 'deep.jsonl'
    conditions = DEEP
    if args.pairs:
        plan = comparisons(path, plan)
        path = args.folder / 'pairs.jsonl'
        conditions = PAIRS
    total = len(plan)
    if args.limit is not None:
        if not 1 <= args.limit <= total:
            parser.error(f'件数は1〜{total}')
        plan = plan[:args.limit]
    if args.verify:
        print(f'照合 {probe.audit(path, plan, conditions)}合法手')
    else:
        args.folder.mkdir(parents=True, exist_ok=True)
        print(f'新規 {probe.run(path, plan, conditions)}件')
    print(f'{path.name} 累計{len(plan)}/{total}件 {time.monotonic()-start:.3f}秒')
    if len(plan) == total:
        rows = probe.load(path, plan, conditions)
        if args.pairs:
            print(Counter((r['group'], verdict(r)) for r in rows))
        else:
            print(Counter((r['group'], r['a'] != r['640000']['move']) for r in rows))


if __name__ == '__main__':
    main()
