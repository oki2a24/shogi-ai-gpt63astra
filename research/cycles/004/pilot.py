"""3候補の予備戦を順番に検査し、異常のある部品を併用しない。"""
import argparse
import fcntl
import json
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import cycle


def main():
    """指定時だけ予備戦の未完分を実行し、開発対局への投入は分ける。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('work', type=Path)
    parser.add_argument('--resume', action='store_true')
    args = parser.parse_args()
    faults = {'time', 'timeout', 'illegal', 'perpetual'}
    with cycle.STARTS.open() as lock:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        for variant, first in [('A', 274), ('B', 282), ('AB', 290)]:
            directory = HERE/variant
            if args.resume:
                directory.mkdir(exist_ok=True)
            binaries = [args.work/variant/'saku/Saku', cycle.ROOT/'saku/Saku']
            plan = cycle.schedule(first, binaries)
            path = directory/'games.jsonl'
            print(variant, flush=True)
            cycle.run(path, plan, binaries, args.resume)
            if not path.exists():
                return
            games = list(map(json.loads, path.read_text().splitlines()))
            if len(games) != 16 or any(g['reason'] in faults for g in games):
                raise SystemExit('未完または異常あり。記録を確認する')


if __name__ == '__main__':
    main()
