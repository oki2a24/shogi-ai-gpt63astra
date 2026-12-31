"""朔1.0の更新用棋譜から探索前に固定する200局面を抽出する。"""
from hashlib import sha256
from io import BytesIO
import json
from pathlib import Path
import random
import sys
from zipfile import ZipFile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
SAKU = ROOT / 'saku'
sys.path.insert(0, str(ROOT / 'minamo/tests'))
from match import History, Position


def verify_bytes(record, name, data):
    """提出時の識別値と異なる入力での測定を防ぐ。"""
    lines = (SAKU / 'results' / record).read_text().splitlines()
    expected = {path: digest for digest, path in map(str.split, lines)}
    if sha256(data).hexdigest() != expected[name]:
        raise ValueError(f'提出版と不一致: {name}')


def sources():
    """保存ZIPまたは生成し直した2世代の棋譜を照合して局番号順に読む。"""
    archive = 'build/Saku-1.0-training.zip'
    if (SAKU / archive).exists():
        data = (SAKU / archive).read_bytes()
        verify_bytes('data.sha', archive, data)
        with ZipFile(BytesIO(data)) as z:
            games = [z.read(name) for name in ('g1', 'g2')]
    else:
        games = [(SAKU / 'build' / name).read_bytes() for name in ('g1', 'g2')]
    for name, data in zip(('g1', 'g2'), games):
        verify_bytes('data.sha', 'build/' + name, data)
    return games[0].splitlines() + games[1].splitlines()


def identity(pos):
    """手番と持駒を保ち、盤面とその左右反転に共通のキーを返す。"""
    board = sorted(pos.board.items())
    mirror = sorted(((10-x, y), piece) for (x, y), piece in board)
    return pos.turn, tuple(min(board, mirror)), frozenset(pos.hand.items())


def classify(pos, repeated):
    """通常の評価教師から外す要因を列挙する。"""
    flags = []
    if pos.checked():
        flags.append('check')
    if repeated:
        flags.append('repeat')
    if pos.declare():
        flags.append('declare')
    if sum(1 for _ in pos.options()) == 1:
        flags.append('forced')
    return flags


def replay(moves):
    """独立審判で平手から再生し、根局面が既出かどうかを返す。"""
    pos = Position()
    history = History(pos)
    for move in moves:
        pos = pos.play(move)
        if history.add(pos) is not None:
            raise ValueError('千日手で終局済み')
    return pos, len(history.visits[pos.key()]) > 1


def _candidate(line, game_id, turn, low, high, rng):
    """指定区間に有効手があれば、その直前を再生して返す。"""
    number, _, *words = line.decode().split()
    if int(number) != game_id:
        raise ValueError(f'局番号不一致: {game_id}')
    choices = [p for p in range(low, min(high, len(words)))
               if p % 2 == turn and not words[p].endswith('/32000')]
    if not choices:
        return None
    ply = rng.choice(choices)
    moves = [w.split('/')[0] for w in words[:ply]]
    pos, repeated = replay(moves)
    played, score = words[ply].split('/')
    pos.play(played)
    return identity(pos), dict(id=game_id, turn=pos.turn, ply=ply, history=' '.join(moves),
                               played=played, source_cp=int(score), flags=classify(pos, repeated))


def draw():
    """世代、序盤条件、手番、手数帯を指定し、各局から最大1件採る。"""
    games = sources()
    previous = HERE.parent / 'continuations.jsonl'
    excluded = {json.loads(line)['id'] for line in previous.read_text().splitlines()}
    rows, seen = [], set()
    for gen, ids in [(1, range(18000)), (2, range(18000, 32000))]:
        for mix, quotas in [(48, (4, 4, 3)), (76, (13, 13, 13))]:
            pool = [i for i in ids if i % 10 and i not in excluded
                    and (i % 4 == 2) == (mix == 48)]
            rng = random.Random(f'20261231/{gen}/{mix}')
            rng.shuffle(pool)
            slots = [(turn, low, high) for turn in (0, 1)
                     for (low, high), count in zip([(0, 40), (40, 90), (90, 236)], quotas)
                     for _ in range(count)]
            for slot in slots:
                while pool:
                    i = pool.pop()
                    result = _candidate(games[i], i, *slot, rng)
                    if result and result[0] not in seen:
                        key, row = result
                        seen.add(key)
                        rows.append(dict(row, generation=gen, mix=mix))
                        break
                else:
                    raise ValueError(f'標本不足: {gen} {mix} {slot}')
    return rows
