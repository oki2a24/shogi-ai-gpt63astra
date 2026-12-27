"""同梱の独立審判で全候補手と王手・宣言・静止探索の対象を検査する。"""
import json
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT.parent / 'minamo/tests'))
from differential import compare
from referee import Position


def verify(paths):
    """棋譜に含まれる全局面で、選ばれなかった手まで照合する。"""
    # why: USIで出力された手が正しくても候補集合や詰みの応手に漏れがあり得る。
    count = moves = 0
    with subprocess.Popen([ROOT/'build/enumerate-test'], text=True, stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE) as engine:
        try:
            for path in paths:
                for row in Path(path).read_text().splitlines():
                    game = json.loads(row)
                    sequence = ['startpos'] + game['opening'].split()
                    sequence.extend(m for m, *_ in game['moves'] if m not in ('resign', 'win'))
                    for i, move in enumerate(sequence):
                        pos = Position() if not i else pos.play(move)
                        print(move, file=engine.stdin, flush=True)
                        moves += compare(pos, engine.stdout.readline())
                        count += 1
        finally:
            engine.stdin.close()
        assert engine.wait() == 0
    print(f'{count}局面、{moves}合法手が一致')


if __name__ == '__main__':
    verify(sys.argv[1:])
