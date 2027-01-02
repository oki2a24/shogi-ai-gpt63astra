"""指定回の予備戦までに使用済みの開始を除いて次の集合を生成する。"""
import argparse
import json
import extra


def draw(number, start, count):
    """各戦型から同数の未使用の枝を選ぶ。後の開発棋譜は参照しない。"""
    if number < 14 or start < 834 or count <= 0:
        raise ValueError('第14回以降の新しい開始を指定してください')
    sample = extra.openings.sample
    seen = extra.reserved()
    sources = [extra.here/'extra.jsonl', extra.here/'pilots.jsonl']
    games = []
    for i in range(10,number+1):
        folder = extra.here/f'{i:03d}'
        paths = list(folder.rglob('games.jsonl'))
        if not paths:
            raise ValueError(f'第{i}回の予備戦がありません')
        games.extend(paths)
        if i < number:
            games.extend(folder.rglob('*-games.jsonl'))
            for name in ('dev1','dev2','main','pilot'):
                sources.extend(folder.rglob(name+'.jsonl'))
        else:
            sources.extend(folder.rglob('pilot.jsonl'))
    seen.update(extra.played_files(games))
    for source in sources:
        for row in map(json.loads,source.read_text().splitlines()):
            if row['index'] >= start:
                raise ValueError(f'使用済みの開始番号 {row["index"]}')
            words = row['opening'].split()
            for n in range(len(words)-4,len(words)+1):
                seen.add(sample.identity(sample.replay(words[:n])[0]))
    yield from extra._select(seen,start,count,f'pool/{number}/{start}/')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('number',type=int)
    parser.add_argument('start',type=int)
    parser.add_argument('count',type=int)
    args = parser.parse_args()
    for row in draw(args.number,args.start,args.count):
        print(json.dumps(row,ensure_ascii=False,separators=(',',':')))
