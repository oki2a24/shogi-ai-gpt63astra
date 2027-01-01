"""8戦型の自作手順を、評価値や対局結果を使わずに3集合へ分離する。"""
from itertools import product
import json
import os
from pathlib import Path
import random
import re
import sys
from unittest.mock import patch

from formations import FAMILIES

HERE = Path(__file__).resolve().parent
FILE = HERE / 'openings.jsonl'
ROOT = HERE.parents[2]
sys.path.insert(0, str(HERE.parent / 'pilot'))
import sample
sys.path.insert(0, str(ROOT / 'kasumi/tests'))
with patch.dict(os.environ, ROOT=str(ROOT), BASE=str(ROOT)):
    import league


def _variants(name, reserved):
    """先後の分岐が揃って以降、既存・採用済みのいずれとも合流しない32件を選ぶ。"""
    stem, black, white = FAMILIES[name]
    base, _ = sample.replay(stem.split())
    pairs = list(product(black, white))
    random.Random(f'20261231/{name}').shuffle(pairs)
    selected = []
    for first, second in pairs:
        moves = [m for pair in zip(first.split(), second.split(), strict=True) for m in pair]
        pos = base
        keys = set()
        for n, move in enumerate(moves, 1):
            pos = pos.play(move)
            if n >= 2:
                keys.add(sample.identity(pos))
        if len(keys) != 5 or keys & reserved or pos.checked() or pos.declare() or pos.lost():
            continue
        reserved.update(keys)
        branch = ' '.join([stem, *moves[:2]])
        selected.append(dict(family=name, branch=branch, opening=' '.join([stem, *moves])))
        if len(selected) == 32:
            return selected
    raise ValueError(f'{name}の開始不足 {len(selected)}/32')


def _submitted():
    """提出55組での実際の進行も最長の自作手順と同じ26手まで除く。"""
    for line in (ROOT / 'README.md').read_text().splitlines():
        if not line.startswith('| ') or ' 対 ' not in line:
            continue
        for file in re.findall(r'\]\(([^)]+\.jsonl)\)', line):
            for game in map(json.loads, (ROOT / file).read_text().splitlines()):
                pos = sample.Position()
                moves = game['opening'].split() + [move for move, _, _ in game['moves']]
                for move in moves[:26]:
                    if move in ('resign', 'win'):
                        break
                    pos = pos.play(move)
                    yield sample.identity(pos)


def draw():
    """開始番号162から戦型を巡回し、開発用各32件と本判定用192件を固定する。"""
    if len(league.starts) != 162:
        raise ValueError('既存開始の件数が不一致')
    reserved = {sample.identity(sample.replay(line.split())[0]) for line in league.starts}
    reserved.update(_submitted())
    groups = [_variants(name, reserved) for name in FAMILIES]
    rows = []
    for n, block in enumerate(zip(*groups, strict=True)):
        split = 'dev1' if n < 4 else 'dev2' if n < 8 else 'main'
        for row in block:
            rows.append(dict(index=162+len(rows), set=split, other=8 <= n < 16, **row))
    return rows


if __name__ == '__main__':
    for row in draw():
        print(json.dumps(row, ensure_ascii=False, separators=(',', ':')))
