"""正式版の履歴と、候補ごとの次の対局条件を確認する。"""
import argparse
import fcntl
from hashlib import sha256
import json
from pathlib import Path
import subprocess
import sys

import cycle

sys.path.insert(0, str(cycle.STARTS.parent))
import development
import score

REGISTRY = 'research/cycles/versions.txt'
STAGES = ('pilot', 'dev1-clock', 'dev1-nodes', 'dev2-clock', 'dev2-nodes',
          'main', 'nagi', 'hibiki')


def versions(lines):
    """欠番と重複を拒否し、現行版と次の版番号を返す。"""
    if not lines or lines != [f'1.{i}' for i in range(len(lines))]:
        raise ValueError('正式版の履歴が不連続')
    return lines[-1], f'1.{len(lines)}'


def current():
    """登録コミットが完了した版を基準にする。"""
    data = subprocess.check_output(['git', 'show', 'HEAD:'+REGISTRY], cwd=cycle.ROOT)
    return versions(data.decode().splitlines())


def judge(stage, groups, games):
    """開発の節点戦では反則だけを判定し、時計戦では既存の得点規則を適用する。"""
    if stage == 'pilot':
        result = cycle.verdict(games)
        return '通過' if result == '開発対局へ' else result
    kind = 'development' if stage.startswith('dev') else 'main' if stage == 'main' else 'other'
    if len(games) < 2*sum(map(len, groups)):
        return '未完'
    result = score.assess(kind, groups, games)
    passed = result['faults'] == 0 if stage.endswith('nodes') else result['passed']
    print('得点率', result['rate'], '95%区間', result['interval'],
          '上限を全敗扱い', result['limits_as_losses']['rate'], '反則等', result['faults'])
    if kind == 'main' and not result['faults'] and result['rate'] >= .55 and not passed:
        return '保留'
    return '通過' if passed else '打ち切り'


def play(meta, binaries):
    """指定した名前のUSIを起動し、時計または節点の対局を行う。"""
    mode = meta['mode']
    with (
        development.player(binaries[0], meta['names'][0], mode) as trial,
        development.player(binaries[1], meta['names'][1], mode) as base,
    ):
        players = (base, trial) if meta['candidate'] else (trial, base)
        return {**meta, **cycle.match.play_game(players, meta['opening'], meta['ms'], cycle.CAP)}


def stage_plan(stage, rows, binaries, names):
    """開始と戦型、時計、実行ファイルを固定する。"""
    families = list(development.openings.FAMILIES)
    groups = [[r['index'] for r in rows if r['family'] == family] for family in families]
    count = 32 if stage.startswith('dev') else 192 if stage == 'main' else 64
    if len(rows) != count or any(len(g) != count//8 for g in groups):
        raise ValueError('戦型別の開始件数が不一致')
    hashes = [sha256(p.read_bytes()).hexdigest() for p in binaries]
    if hashes[0] == hashes[1]:
        raise ValueError('同一バイナリ')
    nodes = stage.endswith('nodes')
    plan = {(r['index'], side): dict(index=r['index'], candidate=side, opening=r['opening'],
            family=r['family'], hashes=hashes, names=names, stage=stage, book=False,
            cap=cycle.CAP, overhead=cycle.MARGIN, mode='nodes' if nodes else 'clock',
            nodes=development.NODES if nodes else None,
            ms=development.WATCHDOG if nodes else cycle.CLOCK)
            for r in rows for side in (0, 1)}
    return plan, groups


def advance(folder, candidate, first, batch, base, target):
    """予備から順に再検査し、未完の最初の条件だけを実行する。"""
    baseline = cycle.ROOT/('saku' if base == '1.0' else 'saku-'+base)/'Saku'
    binaries = [candidate, baseline]
    pilot = folder/'pilot.jsonl'
    plan = cycle.schedule(first, binaries, pilot if pilot.exists() else cycle.STARTS)
    groups = []
    used = {i for i, _ in plan}
    openings = {r['opening'] for r in plan.values()}
    rows = []
    for stage in STAGES:
        if stage != 'pilot':
            split = stage.split('-')[0] if stage.startswith('dev') else 'main'
            if stage in ('dev1-clock', 'dev2-clock', 'main'):
                source = folder/(split+'.jsonl')
                if not source.exists():
                    print('開始集合を固定', source)
                    return
                rows = list(map(json.loads, source.read_text().splitlines()))
                for row in rows:
                    if row['index'] in used or row['opening'] in openings:
                        raise ValueError('開始の重複')
                    used.add(row['index'])
                    openings.add(row['opening'])
            opponent = baseline
            name = 'Saku '+base
            if stage in ('nagi', 'hibiki'):
                opponent = cycle.ROOT/stage/stage.title()
                name = stage.title()+' 1.0'
            binaries = [candidate, opponent]
            subset = rows[:64] if stage in ('nagi', 'hibiki') else rows
            plan, groups = stage_plan(stage, subset, binaries, ['Saku '+target, name])
        path = folder/('games.jsonl' if stage == 'pilot' else stage+'-games.jsonl')
        games = cycle.run(path, plan, binaries, False, batch=0)
        if len(games) < len(plan) and batch:
            games = cycle.run(path, plan, binaries, True, batch=batch,
                              player=cycle.play if stage == 'pilot' else play)
            batch = 0
        verdict = judge(stage, groups, games)
        points = sum(.5 if g['winner'] is None else g['winner'] == g['candidate'] for g in games)
        print(stage, verdict, f'{len(games)}/{len(plan)}局', points, '点')
        if verdict != '通過':
            return
        if stage == 'dev2-nodes':
            print('正式候補を固定', target, next(iter(plan.values()))['hashes'][0])
    print('対局通過。回帰試験・版別登録を確認', target)


def main():
    """引数なしで基準を表示し、候補指定時は最大指定局数を進める。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--trial', type=Path)
    parser.add_argument('--candidate', type=Path)
    parser.add_argument('--first', type=int)
    parser.add_argument('--games', type=int, default=0)
    args = parser.parse_args()
    base, target = current()
    print('現行版', base, '次の版', target)
    if not args.trial and (args.games or args.candidate or args.first is not None):
        parser.error('実験ディレクトリを指定してください')
    if args.trial:
        if not args.candidate or args.first is None or args.games < 0:
            parser.error('候補・開始番号・非負の局数が必要')
        with cycle.STARTS.open() as lock:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
            advance(args.trial, args.candidate, args.first, args.games, base, target)


if __name__ == '__main__':
    main()
