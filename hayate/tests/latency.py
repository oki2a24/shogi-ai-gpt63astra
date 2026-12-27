"""独立したUSIクライアントから短い固定時間での最悪応答を測る。"""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from threading import Barrier
import argparse
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT.parent / 'minamo/tests'))
from match import engine, STANDARD
from referee import Position


def main():
    """全プロセスが同時に思考を始めるときの応答を外部時計で検査する。"""
    # why: 1プロセスだけでは、並列対局中のOSによる実行待ちの影響を確かめられない。
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--workers', type=int, default=7)
    parser.add_argument('--ms', type=int, default=140)
    parser.add_argument('--rounds', type=int, default=32)
    args = parser.parse_args()
    gate = Barrier(args.workers, timeout=10)

    def run(index):
        times = []
        with engine(ROOT/'Hayate', args.ms, False, None) as choose:
            for i in range(args.rounds):
                opening = STANDARD[(i+index) % len(STANDARD)]
                p = Position()
                for m in opening.split():
                    p = p.play(m)
                request = 'position startpos' + (' moves '+opening if opening else '')
                gate.wait()
                move, ms, _ = choose(request)
                p.play(move)
                times.append(ms)
        return times

    with ThreadPoolExecutor(max_workers=args.workers) as pool:
        times = sorted(x for group in pool.map(run, range(args.workers)) for x in group)
    over = sum(ms >= args.ms for ms in times)
    print(f'{len(times)}応答 中央値 {times[len(times)//2]}ms 最大 {times[-1]}ms 超過 {over}')
    if over:
        sys.exit(1)


if __name__ == '__main__':
    main()
