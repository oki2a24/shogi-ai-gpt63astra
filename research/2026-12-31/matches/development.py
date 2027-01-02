"""固定済みの候補Bと朔1.0を開発用2組だけで比較し、各局の完了時に保存する。"""
import argparse
from concurrent.futures import ThreadPoolExecutor, as_completed
from contextlib import contextmanager
from hashlib import sha256
import json
import os
from pathlib import Path
import select
import subprocess
import tempfile
import time

import openings
import score
import audit
import match

SAKU = openings.ROOT / 'saku/Saku'
ORIGINAL = 'd9b612396d3363a816ba9adbe7857aab34f9e33ad0bcbbcf6e89ccba3d35fa3e'
TRIAL = 'aa9410474036934e10d1e77f7eba3eb2cbd5cec603a423a3d40818d83503d581'
WEIGHTS = '88ee6814814ffd7e91fb2e44e526963c258886ff29d98ff8b03294adc47d0a7b'
BASE_WEIGHTS = '3ec362339972c43cd53b6c2ecdb66b36f8971806babcbc7467703db6699be737'
STARTS = 'ba4707aa5e07f99c6d63dca278ebc674f242e812b082d2c1fdfb61aa38cf9c99'
JOBS = 6
CAP = 256
CLOCK = 240
NODES = 160000
OVERHEAD = 120
WATCHDOG = 10000
MODES = ('clock', 'nodes')


def check_files(binary):
    """実行ファイルと両方の整数係数が前回の識別値と違えば対局を開始しない。"""
    for path, expected in ((binary, TRIAL), (SAKU, ORIGINAL),
                           (binary.parent/'patterns.inc', WEIGHTS),
                           (SAKU.parent/'src/patterns.inc', BASE_WEIGHTS)):
        if sha256(path.read_bytes()).hexdigest() != expected:
            raise ValueError(f'対局対象が不一致 {path}')


def plan(split):
    """番号順の開発用1組だけを確定済みのファイルから返す。"""
    data = openings.FILE.read_bytes()
    if split not in ('dev1', 'dev2') or sha256(data).hexdigest() != STARTS:
        raise ValueError('開発用の開始集合が不一致')
    return [r for r in map(json.loads, data.splitlines()) if r['set'] == split]


def metadata(row, side, mode):
    """各対局に対応する条件と識別値をまとめる。"""
    if mode not in MODES or type(side) is not int or side not in (0, 1):
        raise ValueError('未知の条件または手番')
    return dict(index=row['index'], opening=row['opening'], family=row['family'], split=row['set'],
                candidate=side, mode=mode, jobs=JOBS, cap=CAP, book=False, ponder=False,
                hash_mib=64, threads=1, overhead=OVERHEAD, ms=CLOCK if mode == 'clock' else WATCHDOG,
                nodes=NODES if mode == 'nodes' else None, binary=TRIAL, weights=WEIGHTS,
                opponent=ORIGINAL, opponent_weights=BASE_WEIGHTS, starts=STARTS)


@contextmanager
def player(binary, name, mode):
    """毎局別のUSIプロセスを用意し、goの送信から最善手の受信までを計る。"""
    with subprocess.Popen([binary], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          bufsize=0) as proc:
        pending = bytearray()

        def send(text):
            proc.stdin.write((text+'\n').encode())

        def read(prefix, seconds):
            end = time.monotonic()+seconds
            while True:
                while b'\n' not in pending:
                    left = end-time.monotonic()
                    if left <= 0 or not select.select([proc.stdout], [], [], left)[0]:
                        raise TimeoutError(binary)
                    chunk = os.read(proc.stdout.fileno(), 8192)
                    if not chunk:
                        raise RuntimeError(f'USIの途中終了 {binary}')
                    pending.extend(chunk)
                n = pending.index(10)
                line = pending[:n].decode().strip()
                del pending[:n+1]
                if line.startswith('info string invalid'):
                    raise ValueError(line)
                yield line
                if line.startswith(prefix):
                    return

        def choose(position):
            send(position)
            begin = time.monotonic_ns()
            send(f'go movetime {CLOCK}' if mode == 'clock' else f'go nodes {NODES}')
            depth = 0
            for line in read('bestmove ', CLOCK/1000+2 if mode == 'clock' else WATCHDOG/1000):
                if line.startswith('info depth '):
                    fields = line.split()
                    depth = int(fields[2])
                    if mode == 'nodes' and int(fields[fields.index('nodes')+1]) > NODES:
                        raise ValueError('節点上限超過')
            # 審判が保存する小数3桁と時間切れ判定の境界を一致させる。
            elapsed = ((time.monotonic_ns()-begin)//1000)/1000
            return line.split()[1], elapsed, depth

        try:
            send('usi')
            if 'id name '+name not in list(read('usiok', 10)):
                raise ValueError('機種名が不一致')
            for option, value in [('USI_Hash', 64), ('USI_Ponder', 'false'),
                                  ('UseBook', 'false'), ('MoveOverhead', OVERHEAD)]:
                send(f'setoption name {option} value {value}')
            send('isready')
            list(read('readyok', 10))
            send('usinewgame')
            send('isready')
            list(read('readyok', 10))
            yield choose
        finally:
            if proc.poll() is None:
                send('quit')
                try:
                    proc.wait(timeout=3)
                except subprocess.TimeoutExpired:
                    proc.kill()


def play(row, side, mode, binary, cutoff):
    """残り75秒未満での投入を避け、時計と節点で別々に審判を起動する。"""
    if cutoff-time.time() < 75:
        return None
    meta = metadata(row, side, mode)
    with player(binary, 'Saku experiment B', mode) as trial, player(SAKU, 'Saku 1.0', mode) as base:
        pair = (base, trial) if side else (trial, base)
        game = match.play_game(pair, row['opening'], meta['ms'], CAP)
    return {**game, **meta}


def verify(game, row, side, mode):
    """手順・先後・設定・識別値を確認し、独立審判で全応答を再生する。"""
    expected = metadata(row, side, mode)
    if any(type(game.get(k)) is not type(v) or game.get(k) != v for k, v in expected.items()):
        raise ValueError(f"対局条件が不一致 {row['index']} {side}")
    audit.replay(game, CAP)


def load(path, rows, mode):
    """欠けた側だけ再開できるよう、同一条件かつ重複のない記録を読む。"""
    saved = {}
    if not path.exists():
        return saved
    by_index = {r['index']: r for r in rows}
    for game in map(json.loads, path.read_text().splitlines()):
        index, side = key = game['index'], game['candidate']
        if key in saved or index not in by_index:
            raise ValueError(f'予定外または重複 {key}')
        verify(game, by_index[index], side, mode)
        saved[key] = game
    return saved


def run(path, rows, mode, binary, cutoff):
    """完了ごとに開始番号・先後順でファイルを置換し、異常時も完了分を残す。"""
    saved = load(path, rows, mode)
    if cutoff-time.time() >= 75:
        with tempfile.TemporaryDirectory(dir=path.parent) as work, ThreadPoolExecutor(JOBS) as pool:
            pending = {pool.submit(play, r, c, mode, binary, cutoff): (r, c)
                       for r in rows for c in (0, 1) if (r['index'], c) not in saved}
            for task in as_completed(pending):
                game = task.result()
                if game is None:
                    continue
                row, side = pending[task]
                verify(game, row, side, mode)
                saved[row['index'], side] = game
                target = Path(work)/'progress'
                with target.open('w') as out:
                    for key in sorted(saved):
                        print(json.dumps(saved[key], ensure_ascii=False, separators=(',', ':')), file=out)
                target.replace(path)
                print(time.strftime('%H:%M:%S'), mode, len(saved), row['index'], side, flush=True)
    return [saved[k] for k in sorted(saved)]


def results(folder, split):
    """両条件の完了と両側の再生を必須とし、同時間の得点率だけを選別に使う。"""
    rows = plan(split)
    groups = [[r['index'] for r in rows if r['family'] == f] for f in openings.FAMILIES]
    report = {}
    for mode in MODES:
        games = load(folder/f'{split}-{mode}.jsonl', rows, mode)
        report[mode] = score.assess('development', groups, games.values())
    report['passed'] = report['clock']['passed'] and report['nodes']['faults'] == 0
    return report


def require_pass(folder):
    """1組目を通過した場合だけ2組目を許可する。"""
    if not results(folder, 'dev1')['passed']:
        raise ValueError('開発1組目は不通過')


def main():
    """対局の投入期限をUNIX秒で指定する。省略時は保存済み対局の検査のみ行う。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path)
    parser.add_argument('split', choices=('dev1', 'dev2'))
    parser.add_argument('--binary', type=Path)
    parser.add_argument('--cutoff', type=int)
    args = parser.parse_args()
    if args.split == 'dev2':
        require_pass(args.folder)
    if args.cutoff is not None:
        if not args.binary:
            parser.error('実行ファイルが必要')
        check_files(args.binary)
        args.folder.mkdir(parents=True, exist_ok=True)
        rows = plan(args.split)
        for mode in MODES:
            path = args.folder/f'{args.split}-{mode}.jsonl'
            games = run(path, rows, mode, args.binary, args.cutoff)
            if len(games) != len(rows)*2:
                print(mode, len(games), '局で中断。未完のため判定しない')
                return
    print(json.dumps(results(args.folder, args.split), ensure_ascii=False))


if __name__ == '__main__':
    main()
