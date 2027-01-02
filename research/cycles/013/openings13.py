"""第13回の予備までを除外し、開発用の開始を追加する。"""
import json
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import extra


def draw():
    """未使用の分岐を戦型ごとに8本ずつ選ぶ。"""
    sample = extra.openings.sample
    root = extra.here
    seen = extra.reserved()
    seen.update(extra._played([root/f'{i:03d}' for i in (10,11,12)]))
    for path in (root/'extra.jsonl',root/'pilots.jsonl',root/'012/b/main.jsonl'):
        for row in map(json.loads,path.read_text().splitlines()):
            words = row['opening'].split()
            for n in range(len(words)-4,len(words)+1):
                seen.add(sample.identity(sample.replay(words[:n])[0]))
    for path in (root/'013').glob('*/games.jsonl'):
        for game in map(json.loads,path.read_text().splitlines()):
            pos = sample.Position()
            for move in (game['opening'].split()+[m[0] for m in game['moves']])[:28]:
                if move in ('win','resign'):
                    break
                pos = pos.play(move)
                seen.add(sample.identity(pos))
    yield from extra._select(seen,770,8,'dev13/')


if __name__ == '__main__':
    for row in draw():
        print(json.dumps(row,ensure_ascii=False,separators=(',',':')))
