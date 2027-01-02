"""朔とMuseの先後ペアを既存の審判で比較する。"""
from concurrent.futures import ThreadPoolExecutor, as_completed
from contextlib import contextmanager
from pathlib import Path
from collections import Counter
import json
import os
import select
import subprocess
import sys
import time

root = Path(__file__).resolve().parents[3]
work = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else Path.cwd()
sys.path[:0] = [str(root/'minamo/tests'), str(root/'research/2026-12-31/matches')]
import audit
import match

mode = sys.argv[1]
if mode not in ('clock', 'nodes'):
    raise SystemExit('計測条件は clock または nodes を指定してください')
rows = [r for r in map(json.loads, (root/'research/2026-12-31/matches/openings.jsonl').read_text().splitlines())
        if 226 <= r['index'] <= 241]
engines = (root/'saku/Saku', work/'target/release/shogi-ai-rs')
weights = Path.home()/'shogi-ai-muse/weights/nnue_weights_lv24.json'
clock, cap, nodes = 100, 256, 40000
limit = clock if mode == 'clock' else 10000

@contextmanager
def process(index):
    """USIの設定を確認し、各着手の応答時間と探索深さを返す。"""
    env = os.environ.copy()
    env.update(SHOGI_NNUE_MODE='quant', SHOGI_NNUE_WEIGHTS=str(weights))
    with subprocess.Popen([engines[index]], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          cwd=work, env=env, bufsize=0) as proc:
        pending = bytearray()
        def send(command):
            proc.stdin.write((command + '\n').encode())

        def read(prefix, seconds):
            deadline = time.monotonic() + seconds
            while True:
                while b'\n' not in pending:
                    left = deadline - time.monotonic()
                    if left <= 0 or not select.select([proc.stdout], [], [], left)[0]:
                        raise TimeoutError(engines[index])
                    chunk = os.read(proc.stdout.fileno(), 8192)
                    if not chunk:
                        raise RuntimeError(f'USI途中終了 {engines[index]}')
                    pending.extend(chunk)
                end = pending.index(10)
                line = pending[:end].decode().strip()
                del pending[:end+1]
                if line.startswith('info string invalid'):
                    raise ValueError(line)
                yield line
                if line.startswith(prefix):
                    return

        stats = Counter()
        def choose(position):
            send(position)
            start = time.monotonic_ns()
            send(f'go movetime {clock}' if mode == 'clock' else f'go nodes {nodes}')
            depth = count = 0
            for line in read('bestmove ', 10):
                if line.startswith('info depth '):
                    fields = line.split()
                    depth, count = int(fields[2]), int(fields[4])
            stats['moves'] += 1
            stats['without_search'] += depth == 0
            stats['reported_nodes'] += count
            stats['node_limit_exceeded'] += mode == 'nodes' and count > nodes
            return line.split()[1], (time.monotonic_ns()-start)//1000/1000, depth

        try:
            send('usi')
            identity = list(read('usiok', 10))
            assert any(line.startswith(('id name Saku 1.0', 'id name shogi-ai-rs (f4d5fcdf')[index])
                       for line in identity), identity
            opts = (('USI_Hash', 64), ('USI_Ponder', 'false'), ('UseBook', 'false'),
                    ('MoveOverhead', 5)) if index == 0 else (('Difficulty', 'Lv24'),)
            for key, value in opts:
                send(f'setoption name {key} value {value}')
            send('usinewgame')
            send('isready')
            list(read('readyok', 10))
            yield choose, stats
        finally:
            if proc.poll() is None:
                try:
                    send('quit')
                    proc.wait(timeout=2)
                except (BrokenPipeError, subprocess.TimeoutExpired):
                    proc.kill()

def play(row, side):
    """先後を指定して対局し、審判で棋譜を再生する。"""
    with process(0) as (saku, saku_stats), process(1) as (muse, muse_stats):
        game = match.play_game((muse, saku) if side else (saku, muse),
                               row['opening'], limit, cap)
    game.update(index=row['index'], family=row['family'], candidate=side,
                saku_stats=saku_stats, muse_stats=muse_stats)
    audit.replay(game, cap)
    return game

if __name__ == '__main__':
    with (work/f'{mode}.jsonl').open('x') as out, ThreadPoolExecutor(4) as pool:
        for task in as_completed(pool.submit(play, row, side) for row in rows for side in (0,1)):
            game = task.result()
            print(json.dumps(game, ensure_ascii=False), file=out, flush=True)
            print(mode, game['index'], game['candidate'], game['winner'], game['reason'], flush=True)
