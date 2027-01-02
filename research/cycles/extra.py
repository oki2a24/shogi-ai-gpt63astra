"""既存の駒組みと端歩を組み合わせ、未使用の開始を戦型ごとに追加する。"""
from itertools import product
import json
from pathlib import Path
import random
import sys

here = Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent/'2026-12-31/matches'))
import openings


def reserved():
    """既存の開始と枝元、過去の実戦での序盤を除外する。"""
    sample = openings.sample
    seen = {sample.identity(sample.replay(s.split())[0]) for s in openings.league.starts}
    seen.update(openings._submitted())
    for row in map(json.loads,openings.FILE.read_text().splitlines()):
        words = row['opening'].split()
        for n in range(len(words)-4,len(words)+1):
            seen.add(sample.identity(sample.replay(words[:n])[0]))
    roots = [here.parent/'2026-12-31/matches/games', here.parent/'2027-01-02']
    roots.extend(here/f'{i:03d}' for i in range(1,10))
    seen.update(_played(roots))
    return seen


def _played(roots):
    return played_files(p for root in roots for p in root.rglob('*.jsonl'))


def played_files(paths):
    """指定した棋譜の序盤28手までを左右反転込みで返す。"""
    sample = openings.sample
    for path in sorted(paths):
        with path.open() as file:
            for line in file:
                row = json.loads(line)
                if 'opening' not in row or 'winner' not in row or 'moves' not in row:
                    break
                moves = row['opening'].split()+[m[0] for m in row['moves']]
                pos = sample.Position()
                for move in moves[:28]:
                    if move in ('win','resign'):
                        break
                    pos = pos.play(move)
                    yield sample.identity(pos)


def draw():
    """各戦型で両端の歩の組を巡回し、分岐後の5局面を予約する。"""
    yield from _select(reserved(), 418, 32, '20270102/')


def pilots():
    """第11回後の未使用開始を確認し、予備戦専用の64開始を選ぶ。"""
    seen = set(_played([here/'010', here/'011']))
    for row in map(json.loads, (here/'extra.jsonl').read_text().splitlines()):
        words = row['opening'].split()
        for n in range(len(words)-4, len(words)+1):
            pos, _ = openings.sample.replay(words[:n])
            key = openings.sample.identity(pos)
            if row['index'] >= 450 and key in seen:
                raise ValueError(f"開発開始の重複 {row['index']}")
            seen.add(key)
    seen.update(reserved())
    yield from _select(seen, 674, 8, 'pilot11/')


def _select(seen, start, count, seed):
    groups = []
    for family, (stem, black, white) in openings.FAMILIES.items():
        pairs = list(product(black,white))
        random.Random(seed+family).shuffle(pairs)
        selected = []
        edges = ('1g1f 1c1d','9g9f 9c9d','1g1f 9c9d','9g9f 1c1d')
        for i in range(count):
            edge = edges[(i + len(groups)) % 4]
            for first, second in pairs:
                if set(edge.split()) & set((first+' '+second).split()):
                    continue
                moves = [m for pair in zip(first.split(),second.split(),strict=True) for m in pair]
                prefix = stem+' '+edge
                pos, _ = openings.sample.replay(prefix.split())
                keys = set()
                for n, move in enumerate(moves,1):
                    pos = pos.play(move)
                    if n >= 2:
                        keys.add(openings.sample.identity(pos))
                if len(keys)!=5 or keys & seen or pos.checked() or pos.declare() or pos.lost():
                    continue
                seen.update(keys)
                selected.append(dict(family=family,branch=' '.join([prefix,*moves[:2]]),
                                     opening=' '.join([prefix,*moves])))
                pairs.remove((first, second))
                break
        if len(selected)!=count:
            raise ValueError(f'{family}の開始不足')
        groups.append(selected)
    for i, block in enumerate(zip(*groups,strict=True)):
        for j, row in enumerate(block):
            yield dict(index=start+8*i+j,**row)


if __name__ == '__main__':
    generate = pilots if sys.argv[1:] == ['--pilots'] else draw
    for row in generate():
        print(json.dumps(row,ensure_ascii=False,separators=(',',':')))
