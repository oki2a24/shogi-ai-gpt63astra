"""診断局を残し、朔の更新局から200件ずつ最大100組を固定する。"""
from collections import deque
import json
import random

import sample


def _take(games, pool, seen, rng, turn, low, high):
    """不適合の局を末尾に戻し、採った局だけを候補から取り除く。"""
    for _ in range(len(pool)):
        i = pool.popleft()
        result = sample.candidate(games[i], i, turn, low, high, rng)
        if result and result[0] not in seen:
            key, row = result
            seen.add(key)
            return row
        pool.append(i)
    raise ValueError(f'標本不足: 手番{turn} 手数{low}〜{high-1}')


def draw(batches=100):
    """全組を通して1局1局面とし、各組で初回と同じ層別件数を満たす。"""
    if not 1 <= batches <= 100:
        raise ValueError('組数は1〜100')
    games = sample.sources()
    excluded = {json.loads(s)['id'] for f in
                (sample.HERE / 'results.jsonl', sample.HERE.parent / 'continuations.jsonl')
                for s in f.read_text().splitlines()}
    if len(excluded) != 456:
        raise ValueError('診断局の件数が不一致')
    groups = [[] for _ in range(batches)]
    # 全局面の事前照合で判明した検証局4250の13手後への合流を除く。
    blocked = [x.split('/')[0] for x in games[4250].decode().split()[2:15]]
    seen = {sample.identity(sample.replay(blocked)[0])}
    for gen, ids in [(1, range(18000)), (2, range(18000, 32000))]:
        for mix, quotas in [(48, (3, 4, 4)), (76, (13, 13, 13))]:
            choices = [i for i in ids if i % 10 and i not in excluded
                       and (i % 4 == 2) == (mix == 48)]
            rng = random.Random(f'20261231/scale/{gen}/{mix}')
            rng.shuffle(choices)
            pool = deque(choices)
            # 長い棋譜を先に確保し、短い棋譜は早い手数帯で再利用できるようにする。
            for (low, high), count in zip([(90, 236), (40, 90), (0, 40)], quotas):
                for group in groups:
                    for turn in (0, 1):
                        for _ in range(count):
                            row = _take(games, pool, seen, rng, turn, low, high)
                            group.append(dict(row, generation=gen, mix=mix))
    return [row for group in groups for row in group]


if __name__ == '__main__':
    for source in draw():
        print(json.dumps(source, separators=(',', ':')))
