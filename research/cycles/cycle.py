"""朔の20分枠と先後16局の予備選別を管理する。"""
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor, as_completed
import fcntl
from hashlib import sha256
import json
from pathlib import Path
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT/'minamo/tests'))
import audit
import match

STARTS = ROOT/'research/2026-12-31/matches/openings.jsonl'
CLOCK, MARGIN, CAP = 240, 120, 256


def remaining(start, now, waiting):
    """活動20分から、計算待ちを除いた経過秒を引く。"""
    if not 0 <= waiting <= now-start:
        raise ValueError('待機秒数と開始時刻を確認してください')
    return max(0, 1200-(now-start-waiting))


def finish(start, now, waits, task, reason):
    """待機区間の和を除き、継続が必要なら終了コード3を返す。"""
    end = start
    waiting = 0
    for a, b in sorted(waits):
        if not start <= a <= b <= now:
            raise ValueError('待機区間が活動枠外か逆順です')
        waiting += max(0, b-max(a, end))
        end = max(end, b)
    left = remaining(start, now, waiting)
    if not task.strip() or (reason is not None and not reason.strip()):
        raise ValueError('再開先や例外理由を空白にできません')
    print(f'活動{now-start-waiting}秒 待機{waiting}秒 残り{left}秒')
    if left > 180 and reason is None:
        print('継続', task)
        return 3
    print('終了記録へ', reason or '残り3分以内', '再開先', task)
    return 0


def verdict(games):
    """先後が揃い、候補が無反則で勝ち越した場合だけ次段へ進める。"""
    if len(games) != 16:
        return '未完'
    faults = {'time', 'timeout', 'illegal', 'perpetual'}
    if any(g['reason'] in faults and g['winner'] != g['candidate'] for g in games):
        return '打ち切り'
    points = sum(.5 if g['winner'] is None else g['winner'] == g['candidate'] for g in games)
    return '開発対局へ' if points > 8 else '打ち切り'


def schedule(first, binaries, starts=STARTS):
    """8戦型の開始と両バイナリの識別値を固定する。"""
    rows = [r for r in map(json.loads, starts.read_text().splitlines())
            if first <= r['index'] < first+8]
    if (len(rows) != 8 or len({r['family'] for r in rows}) != 8
            or len({r['index'] for r in rows}) != 8 or len({r['opening'] for r in rows}) != 8):
        raise ValueError('8戦型が必要')
    hashes = [sha256(path.read_bytes()).hexdigest() for path in binaries]
    if len(set(hashes)) != 2:
        raise ValueError('別の実行ファイルを指定してください')
    return {(r['index'], side): dict(index=r['index'], candidate=side, opening=r['opening'],
            ms=CLOCK, overhead=MARGIN, cap=CAP, book=False, hashes=hashes)
            for r in rows for side in (0, 1)}


def play(meta, binaries):
    """候補・基準を毎局起動して独立審判で対局する。"""
    with (
        match.engine(binaries[0], CLOCK, False, MARGIN) as trial,
        match.engine(binaries[1], CLOCK, False, MARGIN) as base,
    ):
        players = (base, trial) if meta['candidate'] else (trial, base)
        return {**meta, **match.play_game(players, meta['opening'], CLOCK, CAP)}


def validate(game, plan, saved):
    """重複や設定の混在を拒否し、着手を再生してから登録する。"""
    key = game['index'], game['candidate']
    if key in saved or key not in plan or any(game[k] != v for k, v in plan[key].items()):
        raise ValueError(f'重複または条件不一致 {key}')
    audit.replay(game, CAP)
    saved[key] = game


def run(path, plan, binaries, resume, *, player=None, batch=None):
    """1局ごとに原子的に保存し、再開時は未完の側だけ投入する。"""
    saved = {}
    if path.exists():
        for game in map(json.loads, path.read_text().splitlines()):
            validate(game, plan, saved)
    if resume:
        with tempfile.TemporaryDirectory(dir=path.parent) as temp, ThreadPoolExecutor(4) as pool:
            pending = [meta for k, meta in plan.items() if k not in saved]
            tasks = [pool.submit(player or play, meta, binaries) for meta in pending[:batch]]
            for task in as_completed(tasks):
                validate(task.result(), plan, saved)
                target = Path(temp)/'games'
                target.write_text(''.join(json.dumps(saved[k], separators=(',', ':'))+'\n'
                                          for k in sorted(saved)))
                target.replace(path)
    games = list(saved.values())
    if batch is not None:
        return games
    wins = sum(g['winner'] == g['candidate'] for g in games)
    draws = sum(g['winner'] is None for g in games)
    print(verdict(games), wins, '勝', len(games)-wins-draws, '敗', draws, '分・未決着',
          dict(Counter(g['reason'] for g in games)))


def main():
    """残り時間の確認、予備対局の実行・再検査を行う。"""
    parser = argparse.ArgumentParser(description=__doc__)
    actions = parser.add_subparsers(required=True, dest='action')
    budget = actions.add_parser('budget')
    budget.add_argument('start', type=int)
    budget.add_argument('waiting', type=int)
    check = actions.add_parser('finish')
    check.add_argument('start', type=int)
    check.add_argument('--wait', type=int, nargs=2, action='append', default=[])
    check.add_argument('--next', default='未完条件、独立した小改善、検証環境の順に確認')
    check.add_argument('--blocked')
    pilot = actions.add_parser('pilot')
    pilot.add_argument('record', type=Path)
    pilot.add_argument('first', type=int)
    pilot.add_argument('binaries', nargs=2, type=Path, metavar='binary')
    pilot.add_argument('--resume', action='store_true')
    args = parser.parse_args()
    if args.action == 'finish':
        try:
            raise SystemExit(finish(args.start, int(time.time()), args.wait, args.next, args.blocked))
        except ValueError as error:
            parser.error(str(error))
    if args.action == 'budget':
        print('残り秒', remaining(args.start, int(time.time()), args.waiting))
        return
    plan = schedule(args.first, args.binaries)
    with STARTS.open() as lock:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        run(args.record, plan, args.binaries, args.resume)


if __name__ == '__main__':
    main()
