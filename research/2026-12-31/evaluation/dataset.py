"""同じ学習位置に二つの教師を付け、更新しない検査局と区別する。"""
import argparse
import gzip
from hashlib import sha256
import json
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / 'order'))
import holdout
import sample


def teacher(row, game, score):
    """元棋譜との対応を確認し、選択した着手の直前だけを教師にする。"""
    number, winner, *moves = game.decode().split()
    p = row['ply']
    if (int(number) != row['id'] or not 0 <= row['id'] < 32000 or not row['id'] % 10
            or not 0 <= p < len(moves) or p % 2 != row['turn']
            or [m.split('/')[0] for m in moves[:p]] != row['history'].split()
            or moves[p] != f"{row['played']}/{row['source_cp']}" or abs(score) > 30000):
        raise ValueError(f'教師と棋譜が不一致: {number}')
    return ' '.join([number, winner, *(m + '/32000' for m in row['history'].split()),
                     f"{row['played']}/{score}"])


def validation(line, seen):
    """検査専用の局番号を末尾0にし、重複を除いて全手順を保持する。"""
    number, winner, *words = line.decode().split()
    if not 34480 <= int(number) < 35480:
        raise ValueError('検査用の局番号が範囲外')
    result = [number+'0', winner]
    pos = sample.Position()
    for word in words:
        move, score = word.split('/')
        if score != '32000':
            key = sample.identity(pos)
            if key in seen:
                score = '32000'
            else:
                seen.add(key)
        result.append(f'{move}/{score}')
        pos = pos.play(move)
    return ' '.join(result)


def prepare(work):
    """学習器形式の2組と共通の検査局を新規ファイルに保存する。"""
    raw = gzip.decompress((HERE.parent / 'scale/base.jsonl.gz').read_bytes())
    if sha256(raw).hexdigest() != '2d1f88dcd403eb63eae6ce12cb918c4f809fe56f74dfa81c903ac1b8341cd4f2':
        raise ValueError('第3回の学習用データと不一致')
    games = sample.sources()
    with (work / 'shallow').open('x') as shallow, (work / 'deep').open('x') as deep:
        count = 0
        for row in map(json.loads, raw.splitlines()):
            if row['flags'] or any(row[k]['kind'] != 'cp' for k in ('2170', '20000', '160000')):
                continue
            for out, k in [(shallow, '2170'), (deep, '160000')]:
                print(teacher(row, games[row['id']], row[k]['score']), file=out)
            count += 1
        if count != 19211:
            raise ValueError('学習件数が不一致')
    seen = holdout.excluded()
    with gzip.open(HERE.parent / 'order/results.jsonl.gz') as data:
        for line in data:
            pos, _ = sample.replay(json.loads(line)['history'].split())
            seen.add(sample.identity(pos))
    data = gzip.decompress((HERE / 'games.txt.gz').read_bytes())
    if sha256(data).hexdigest() != '93398e42745299895665758a4dbd279a7b0004db6b0737d3195ff231fbddb627':
        raise ValueError('第4回の検査局と不一致')
    checks = data.splitlines()
    if [int(line.split()[0]) for line in checks] != list(range(34480, 35480)):
        raise ValueError('検査局の件数または順序が不一致')
    with (work / 'valid').open('x') as out:
        for line in checks:
            print(validation(line, seen), file=out)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('work', type=Path)
    prepare(parser.parse_args().work)
