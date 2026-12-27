"""既存の独立した審判を使い、疾風の全候補と照合する。"""
from pathlib import Path
import json
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT.parent / 'minamo/tests'))
from differential import compare
from referee import Position


def main():
    """対局記録の初手から両方の盤面を別々に更新する。"""
    positions = total = 0
    with subprocess.Popen([ROOT / 'build/test-enumerate'], text=True, stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE) as proc:
        for filename in sys.argv[1:]:
            for line in Path(filename).read_text().splitlines():
                game = json.loads(line)
                sequence = ['startpos'] + game['opening'].split()
                sequence += [m for m, _, _ in game['moves'] if m not in ('resign', 'win')]
                for m in sequence:
                    p = Position() if m == 'startpos' else p.play(m)
                    print(m, file=proc.stdin, flush=True)
                    total += compare(p, proc.stdout.readline())
                    positions += 1
        proc.stdin.close()
        if not positions or proc.wait():
            raise RuntimeError('照合できませんでした')
    print(f'{positions}局面、延べ{total}合法手の照合に成功')


if __name__ == '__main__':
    main()
