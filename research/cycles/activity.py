"""同じ活動枠の予備戦を順に進め、計算待ちだけを自動記録する。"""
import argparse
import fcntl
import json
from pathlib import Path
import time
import cycle
import release


def now():
    """活動記録に使う現在のUNIX秒を返す。"""
    return int(time.time())


def start(path, timestamp):
    """開始秒を一度だけ記録し、既存の活動枠の初期化を防ぐ。"""
    with path.open('x') as log:
        print(timestamp,file=log)


def read(path):
    """先頭行の開始秒と、それ以降の待機区間を読み込む。"""
    first, *rows = path.read_text().splitlines()
    return int(first), [json.loads(row) for row in rows]


def pilot(folder, first, binary):
    """登録中の比較基準で予備16局だけを補完し、開発へは投入しない。"""
    base, opponent = release.baseline(release.registry())
    target = release.candidate_name(base,None)
    return release.advance(Path(folder),Path(binary),int(first),16,base,target,opponent,
                           pilot_only=True)


def run(path, jobs, task, reason=None):
    """各投入前と全予定消化後に同じ開始秒で次の作業を判定する。"""
    if reason is not None and jobs:
        raise ValueError('例外終了時に対局を指定できません')
    with cycle.STARTS.open() as lock:
        fcntl.flock(lock,fcntl.LOCK_EX | fcntl.LOCK_NB)
        begin, waits = read(path)
        passed = []
        for job in jobs:
            a = now()
            if cycle.finish(begin,a,waits,f'予備 {job[0]}',None) == 0:
                return 0
            try:
                result = pilot(*job)
            finally:
                interval = [a,now()]
                with path.open('a') as log:
                    print(json.dumps(interval),file=log)
                waits.append(interval)
            if result in ('通過','継続'):
                passed.append(str(job[0]))
            elif result not in ('打ち切り','保留'):
                raise ValueError(f'予備の再検査が必要 {job[0]}')
        if passed:
            task = '次の未完条件へ ' + ' '.join(passed)
        return cycle.finish(begin,now(),waits,task,reason)


def main():
    """活動開始・予備戦の連続実行・終了判定を行う。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('log',type=Path)
    parser.add_argument('--start',action='store_true')
    parser.add_argument('--pilot',nargs=3,action='append',default=[],
                        metavar=('実験先','開始番号','実行ファイル'))
    parser.add_argument('--next',default='未完の判定か次の小改善')
    parser.add_argument('--blocked')
    args = parser.parse_args()
    if args.start:
        start(args.log,now())
    raise SystemExit(run(args.log,args.pilot,args.next,args.blocked))


if __name__ == '__main__':
    main()
