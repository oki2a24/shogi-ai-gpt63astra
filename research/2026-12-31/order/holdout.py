"""局番号34000からの新規自己対局を学習用と分離して400局面を選ぶ。"""
from collections import deque
import gzip
import json
from pathlib import Path
import random
import sys

HERE = Path(__file__).resolve().parent
PILOT = HERE.parent / 'pilot'
sys.path.insert(0, str(PILOT))
import sample
import scale


def excluded():
    """学習用と過去の診断用の根を、左右反転を含めて登録する。"""
    seen = set()
    for path, field in [(HERE.parent / 'scale/base.jsonl.gz', 'history'),
                        (PILOT / 'results.jsonl', 'history'),
                        (HERE.parent / 'continuations.jsonl', 'opening')]:
        with (gzip.open(path) if path.suffix == '.gz' else path.open('rb')) as data:
            for line in data:
                pos = sample.Position()
                for move in json.loads(line)[field].split():
                    pos = pos.play(move)
                seen.add(sample.identity(pos))
    return seen


def select(lines, reserved):
    """制限確率・手番・手数帯ごとの件数を満たし、既出の局面を除く。"""
    games = dict(enumerate(lines, 34000))
    if len(games) != 480 or any(int(s.split()[0]) != i for i, s in games.items()):
        raise ValueError('局34000〜34479を番号順に指定すること')
    seen = set(reserved)
    rows = []
    for mix, quotas in [(48, (16, 17, 17)), (76, (50, 50, 50))]:
        ids = [i for i in games if (i % 4 == 2) == (mix == 48)]
        rng = random.Random(f'20261231/order/{mix}')
        rng.shuffle(ids)
        pool = deque(ids)
        for (low, high), count in zip([(90, 236), (40, 90), (0, 40)], quotas):
            for _ in range(count):
                for turn in (0, 1):
                    row = scale.take(games, pool, seen, rng, turn, low, high)
                    rows.append(dict(row, mix=mix))
    return rows


if __name__ == '__main__':
    lines = gzip.decompress((HERE / 'games.txt.gz').read_bytes()).splitlines()
    for r in select(lines, excluded()):
        print(json.dumps(r, separators=(',', ':')))
