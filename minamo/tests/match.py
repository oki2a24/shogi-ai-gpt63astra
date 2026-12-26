"""二つのUSI実行ファイルを、同一開始手順で先後を入れ替えて比較する。"""
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from contextlib import contextmanager
from pathlib import Path
import argparse
import json
import os
import select
import subprocess
import sys
import time

from referee import Position, Illegal

# 実験前に決めた手順。平手と主要戦型の入口のほか、早い仕掛けと振り飛車も含める。
STANDARD = (
    '',
    '2g2f 8c8d',
    '7g7f 3c3d 6g6f 8c8d',
    '7g7f 8c8d 7i6h 3c3d 6g6f 7a6b',
    '7g7f 3c3d 8h2b+ 3a2b 7i8h 2b3c',
    '5g5f 8c8d 2h5h 8d8e 7g7f 3c3d',
    '7g7f 3c3d 7f7e 8c8d 2h7h 8d8e',
    '2g2f 3c3d 2f2e 2b3c 7g7f 4c4d 3i4h 8b4b',
    '7g7f 8c8d 2g2f 8d8e 8h7g 3c3d 7i8h 2b7g+ 8h7g 3a2b',
    '7g7f 3c3d 2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 2e2d 2c2d 2h2d 8e8f 8g8f 8b8f',
    '2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 2e2d 2c2d 2h2d P*2c 2d2h 8e8f 8g8f 8b8f',
    '7g7f 3c3d 6g6f 8c8d 8h7g 8d8e 2h6h 5a4b 5i4h 4b3b',
    '7g7f 3c3d 2g2f 3d3e 2f2e 8b3b',
    '7g7f 3c3d 2g2f 4c4d 2f2e 2b3c 3i4h 8b3b 5i6h 5a6b',
    '7g7f 8c8d 6g6f 3c3d 7i6h 7a6b 5g5f 5c5d 4i5h 4a3b 6i7h 3a4b',
    '2g2f 3c3d 7g7f 2b8h+ 7i8h 2a3c 3i4h 8c8d',
    '7g7f 3c3d 5g5f 8c8d 2h5h 5c5d 5f5e 5d5e 8h5e 2b5e 5h5e',
    '7g7f 3c3d 1g1f 1c1d 8h2b+ 3a2b',
    '7g7f 3c3d 6g6f 4c4d 7i7h 3a3b 2h6h 8b4b',
    '7g7f 3c3d 2g2f 4c4d 2f2e 2b3c 3i4h 5c5d 5i6h 8b5b',
    '2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 3i3h 7a7b 9g9f 9c9d',
    '7g7f 8c8d 6g6f 3c3d 8h7g 8d8e 9g9f 5a4b 2h7h 4b3b',
    '7g7f 3c3d 6g6f 8c8d 8h7g 8d8e 2h8h 7a6b',
    '7g7f 8c8d 2g2f 8d8e 8h7g 3c3d 7i8h 4a3b 6i7h 2b7g+ 8h7g 3a2b 3i3h 2b3c',
)

# 評価調整後に採った別の24局面。--offset 24 でこの組から始める。
STARTS = STANDARD + (
    '7g7f 3c3d 2g2f 4c4d 3i4h 3a3b 5i6h 8b4b 6h7h 5a6b 5g5f 6b7b 4h5g 4a5b 2f2e 2b3c 6i5h 7b8b 8h7g 7a7b 7h8h',
    '7g7f 8c8d 7i6h 3c3d 6g6f 7a6b 5g5f 5c5d 4i5h 4a3b 6i7h 3a4b 6h7g 4b3c 8h7i 4c4d 7i6h 6a5b 5h6g',
    '2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 3i3h 7a7b 5i5h 5a5b 9g9f 9c9d 3g3f 7c7d',
    '7g7f 3c3d 6g6f 8c8d 8h7g 8d8e 2h6h 5a4b 5i4h 4b3b 4h3h 5c5d 3h2h 3a4b 3i3h 4a5b 7i7h 7a6b 7h6g 6b5c 6g5f',
    '7g7f 3c3d 2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 2e2d 2c2d 2h2d 8e8f 8g8f 8b8f 2d3d 2b3c 3d3f 8f8d 3f2f 5a4a 5i5h',
    '7g7f 8c8d 2g2f 8d8e 8h7g 3c3d 7i8h 4a3b 6i7h 2b7g+ 8h7g 3a4b 3i3h 7a7b 2f2e 4b3c 3g3f 7c7d 3h3g 7b7c 3g4f 7c6d',
    '2g2f 3c3d 2f2e 2b3c 7g7f 4c4d 3i4h 8b3b 5i6h 5a6b 6h7h 6b7b 5g5f 7b8b 6i5h 7a7b 4h5g 3a4b 8h7g 4b4c',
    '7g7f 3c3d 6g6f 4c4d 7i7h 3a3b 2h6h 8b4b 5i4h 5a6b 4h3h 6b7b 3h2h 7b8b 3i3h 7a7b',
    '5g5f 3c3d 2h5h 8c8d 7g7f 8d8e 8h7g 5a4b 5i4h 4b3b 4h3h 7a6b 3h2h 5c5d',
    '7g7f 3c3d 7f7e 8c8d 2h7h 8d8e 7h7f 5a4b 6g6f 4b3b 8h7g 5c5d 5i4h 7a6b',
    '2g2f 8c8d 7g7f 3c3d 8h2b+ 3a2b 7i8h 2b3c 8h7g 8d8e 6i7h 4a3b 3i4h 7a7b 5i6h 5a4b 2f2e 7c7d 4g4f 7b7c 4h4g',
    '2g2f 3c3d 7g7f 4c4d 3i4h 8b4b 5i6h 3a3b 6h7h 5a6b 5g5f 6b7b 6i5h 7b8b 2f2e 2b3c 4h5g 7a7b 3g3f 3b4c',
    '7g7f 8c8d 6g6f 3c3d 7i6h 7a6b 5g5f 5c5d 4i5h 4a3b 6i7h 3a4b 6h6g 4c4d 2g2f 4b4c 3i4h 6a5b 4h5g 6b5c 5i6h 5a4a',
    '2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 3i3h 7a7b 2e2d 2c2d 2h2d P*2c 2d2f 1c1d 1g1f 9c9d 9g9f 7c7d',
    '7g7f 3c3d 2g2f 4c4d 2f2e 2b3c 3i4h 5c5d 5i6h 8b5b 6h7h 5a6b 4i5h 6b7b 5g5f 7b8b 6g6f 7a7b',
    '7g7f 3c3d 8h2b+ 3a2b 7i8h 2b3c 8h7g 8c8d 2g2f 8d8e 6i7h 4a3b 3i3h 7a7b 2f2e 7c7d 3g3f 7b7c 3h3g 5a4b 3g2f',
    '7g7f 3c3d 6g6f 8c8d 8h7g 8d8e 2h8h 7a6b 7i6h 5a4b 6h6g 4b3b 5i4h 5c5d 4h3h 3a4b 3h2h 4a5b 3i3h',
    '2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 2e2d 2c2d 2h2d P*2c 2d2h 8e8f 8g8f 8b8f P*8g 8f8d 3i3h 7a7b 7g7f 3c3d 8h2b+ 3a2b 7i8h 2b3c 8h7g 5a4b',
    '7g7f 3c3d 1g1f 1c1d 2g2f 4c4d 2f2e 2b3c 3i4h 8b3b 5i6h 5a6b 6h7h 6b7b 9g9f 9c9d',
    '7g7f 3c3d 6g6f 8c8d 8h7g 8d8e 2h7h 5a4b 5i4h 4b3b 4h3h 5c5d 3h2h 3a4b 3i3h 4a5b 7i6h 7a6b 6h6g',
    '2g2f 3c3d 2f2e 2b3c 7g7f 3c8h+ 7i8h 3a2b 8h7g 2b3c 6i7h 4a3b 3i3h 8c8d 5i6h 8d8e 3g3f 7a7b',
    '7g7f 3c3d 6g6f 4c4d 7i7h 3a3b 6i6h 4a4b 5g5f 5c5d 2h5h 8b5b 5i4h 5a6b 4h3h 6b7b',
    '2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 9g9f 9c9d 1g1f 1c1d 3i3h 7a7b 7g7f 3c3d 5i6h 5a4b',
    '7g7f 8c8d 2g2f 8d8e 8h7g 3c3d 7i8h 4a3b 6i7h 2b7g+ 8h7g 3a4b 3i3h 7a7b 2f2e 4b3c 3g3f 7c7d 3h3g 7b7c 5i6h 5a4b 4g4f 6c6d 3g4h 7c6b 4h4g 6b6c',
)


class History:
    """連続王手の千日手と通常の千日手を区別する。"""

    def __init__(self, start):
        """開始局面を最初の出現として記録する。"""
        self.checks = []
        self.visits = defaultdict(list)
        self.visits[start.key()].append(0)

    def add(self, pos):
        """4回目なら連続王手の側または引き分けを返す。"""
        self.checks.append((1-pos.turn, pos.checked()))
        visits = self.visits[pos.key()]
        visits.append(len(self.checks))
        if len(visits) < 4:
            return None
        span = self.checks[visits[0]:]
        for side in (0, 1):
            if all(check for player, check in span if player == side):
                return side
        return 'draw'


def play_game(players, start, ms, cap):
    """初期手順を含めて全着手を確認し、上限到達時は勝敗保留にする。"""
    pos = Position()
    history = History(pos)
    moves = start.split()
    for move in moves:
        pos = pos.play(move)
        assert history.add(pos) is None
    result = dict(opening=start, winner=None, reason='limit', moves=[], ms=ms)
    for _ in range(cap):
        side = pos.turn
        request = 'position startpos' + (' moves ' + ' '.join(moves) if moves else '')
        try:
            move, elapsed, depth = players[side](request)
        except TimeoutError:
            result.update(winner=1-side, reason='timeout')
            break
        result['moves'].append([move, round(elapsed, 3), depth])
        if elapsed >= ms:
            result.update(winner=1-side, reason='time')
            break
        if move == 'resign':
            result.update(winner=1-side, reason='no_moves' if pos.lost() else 'resign')
            break
        if move == 'win':
            ok = pos.declare()
            result.update(winner=side if ok else 1-side, reason='declaration' if ok else 'illegal')
            break
        try:
            pos = pos.play(move)
        except Illegal:
            result.update(winner=1-side, reason='illegal')
            break
        moves.append(move)
        repeated = history.add(pos)
        if repeated is not None:
            if repeated == 'draw':
                result.update(reason='draw')
            else:
                result.update(winner=1-repeated, reason='perpetual')
            break
    return result


@contextmanager
def engine(path, ms, book, overhead):
    """一局ごとに新規プロセスを起動し、時計をパイプ送受信の外側で計る。"""
    with subprocess.Popen([path], stdin=subprocess.PIPE, stdout=subprocess.PIPE, bufsize=0) as proc:
        buffer = bytearray()

        def send(text):
            proc.stdin.write((text + '\n').encode())

        def read_until(prefix, timeout=10):
            end = time.monotonic() + timeout
            depth = 0
            while True:
                while b'\n' not in buffer:
                    left = end - time.monotonic()
                    if left <= 0 or not select.select([proc.stdout], [], [], left)[0]:
                        raise TimeoutError(path)
                    chunk = os.read(proc.stdout.fileno(), 8192)
                    if not chunk:
                        raise RuntimeError(f'{path} が途中で終了しました')
                    buffer.extend(chunk)
                index = buffer.index(10)
                line = buffer[:index].decode(errors='replace').strip()
                del buffer[:index+1]
                if line.startswith('info string invalid'):
                    raise ValueError(line)
                if line.startswith('info depth '):
                    depth = int(line.split()[2])
                if line.startswith(prefix):
                    return line, depth

        def choose(command):
            send(command)
            begin = time.monotonic_ns()
            send(f'go movetime {ms}')
            line, depth = read_until('bestmove ', ms/1000 + 2)
            return line.split()[1], (time.monotonic_ns() - begin)/1e6, depth
        try:
            send('usi')
            read_until('usiok')
            send('setoption name USI_Hash value 64')
            if overhead is not None:
                send(f'setoption name MoveOverhead value {overhead}')
            send('setoption name UseBook value ' + ('true' if book else 'false'))
            send('isready')
            read_until('readyok')
            send('usinewgame')
            send('isready')
            read_until('readyok')
            yield choose
        finally:
            if proc.poll() is None:
                send('quit')
                try:
                    proc.wait(timeout=3)
                except subprocess.TimeoutExpired:
                    proc.kill()


def main():
    """結果は一局一行のJSON、進行状況は標準エラーに分ける。"""
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('candidate', type=Path)
    ap.add_argument('opponent', type=Path)
    ap.add_argument('--ms', type=int, default=200)
    ap.add_argument('--overhead', type=int, help='両者に設定する通信余裕（ミリ秒）')
    ap.add_argument('--cap', type=int, default=256)
    ap.add_argument('--pairs', type=int, default=len(STANDARD))
    ap.add_argument('--offset', type=int, default=0)
    ap.add_argument('--workers', type=int, default=1)
    ap.add_argument('--no-book', action='store_true')
    args = ap.parse_args()
    if min(args.ms, args.workers, args.pairs, args.cap) < 1 or args.offset < 0:
        ap.error('時間・並列数・組数・手数は正の値、開始番号は非負の値を指定してください。')

    if args.overhead is not None and not 1 <= args.overhead <= 5000:
        ap.error('通信余裕には1〜5000を指定してください。')

    def run(i):
        index = (i//2 + args.offset) % len(STARTS)
        side = i % 2
        with engine(args.candidate.resolve(), args.ms, not args.no_book, args.overhead) as a, \
                engine(args.opponent.resolve(), args.ms, not args.no_book, args.overhead) as b:
            game = play_game([a,b] if not side else [b,a], STARTS[index], args.ms, args.cap)
        game.update(candidate=side, index=index, book=not args.no_book, overhead=args.overhead)
        return game

    wins = losses = other = 0
    with ThreadPoolExecutor(max_workers=args.workers) as pool:
        for game in pool.map(run, range(args.pairs * 2)):
            if game['winner'] is None:
                other += 1
            elif game['winner'] == game['candidate']:
                wins += 1
            else:
                losses += 1
            print(json.dumps(game), flush=True)
            print(f"{wins}勝{losses}敗{other}その他 {game['reason']} {len(game['moves'])}応答",
                  file=sys.stderr, flush=True)


if __name__ == '__main__':
    main()
