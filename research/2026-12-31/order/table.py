"""第3回の優先表だけから、根とその直下の候補順に加える18個の整数を求める。"""
import csv
import gzip
from hashlib import sha256
import json

import holdout
import sample

DATA = holdout.HERE.parent / 'scale'


def feature(pos, move):
    """打ち・移動と、移動先から自玉・敵玉への最大座標差で番号を返す。"""
    x, y = int(move[2]), ord(move[3]) - 96
    kings = {color: square for square, (color, piece) in pos.board.items() if piece == 'K'}
    index = int(move[1] == '*')
    for color in (pos.turn, 1-pos.turn):
        kx, ky = kings[color]
        distance = max(abs(x-kx), abs(y-ky))
        index = 3*index + (distance >= 3) + (distance >= 5)
    return index


def training():
    """識別値を固定した優先142件から、元の手と優先する手の区分を返す。"""
    pairs = (DATA / 'pairs.jsonl.gz').read_bytes()
    index = (DATA / 'priority.tsv').read_bytes()
    if (sha256(pairs).hexdigest() != 'db3f16b50abc8459fe4975f6f779ccc2fd7db4215817a66b699782701a267f44'
            or sha256(index).hexdigest() != 'f76aed15d27d00d41b7ed471f9031fdf6f7bcb94a514b423899727438b104d0e'):
        raise ValueError('第3回の入力と不一致')
    rows = gzip.decompress(pairs).splitlines()
    for item in csv.DictReader(index.decode().splitlines(), delimiter='\t'):
        row = json.loads(rows[int(item['row'])-1])
        if any(str(row[k]) != item[k] for k in ('id', 'turn', 'ply', 'a', 'b')):
            raise ValueError('優先表と比較対象が不一致')
        pos, _ = sample.replay(row['history'].split())
        yield feature(pos, row['a']), feature(pos, row['b'])


def fit(examples):
    """異なる区分同士の対だけを数え、勝ち越しを0方向へ縮めた整数にする。"""
    wins, losses = [0]*18, [0]*18
    for a, b in examples:
        if a != b:
            wins[b] += 1
            losses[a] += 1
    return [int(800*(w-l)/(w+l+8)) for w, l in zip(wins, losses)]


if __name__ == '__main__':
    print(','.join(map(str, fit(training()))))
