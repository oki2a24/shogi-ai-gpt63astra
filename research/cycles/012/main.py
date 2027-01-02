"""第12回の本判定に不足する32開始を予備専用集合と分けて作る。"""
import json
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import extra


def main():
    """既存の160開始に未使用の各戦型4開始を足す。"""
    sample = extra.openings.sample
    seen = extra.reserved()
    seen.update(extra._played([extra.here / f'{i:03d}' for i in (10,11)]))
    for path in (extra.here / '012').rglob('*games.jsonl'):
        if path.name.startswith(('dev','games')):
            for game in map(json.loads,path.read_text().splitlines()):
                pos = sample.Position()
                for move in (game['opening'].split()+[m[0] for m in game['moves']])[:28]:
                    if move in ('win','resign'):
                        break
                    pos = pos.play(move)
                    seen.add(sample.identity(pos))
    rows = []
    for name in ('extra.jsonl','pilots.jsonl'):
        for row in map(json.loads, (extra.here/name).read_text().splitlines()):
            use = 514 <= row['index'] <= 673
            words = row['opening'].split()
            for n in range(len(words)-4,len(words)+1):
                key = sample.identity(sample.replay(words[:n])[0])
                if use and key in seen:
                    raise ValueError(row['index'])
                seen.add(key)
            if use:
                rows.append(row)
    rows.extend(extra._select(seen, 738, 4, 'main12/'))
    assert len(rows) == 192
    for row in rows:
        print(json.dumps(row,ensure_ascii=False,separators=(',',':')))


if __name__ == '__main__':
    main()
