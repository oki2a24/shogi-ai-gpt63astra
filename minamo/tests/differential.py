"""対局中の全局面で未選択の手も含め、別実装の着手集合と照合する。"""
import argparse
import json
from pathlib import Path
import subprocess

from referee import Position


def compare(pos, line):
    """全合法手、王手、探索で使う取りと成り、入玉宣言を別々に照合する。"""
    # why: 実際の指し手が合法でも、好手や王手回避手を生成し損ねている場合がある。
    legal, checks, tactical = [], [], []
    check = pos.checked()
    for m, child in pos.options():
        legal.append(m)
        if child.checked():
            checks.append(m)
        if check or m.endswith('+') or len(child.board) < len(pos.board):
            tactical.append(m)
    state = [str(int(check)), str(int(pos.declare()))]
    actual = [group.split() for group in line.strip().split('|')]
    if len(actual) != 4:
        raise ValueError('照合用エンジンの応答が不完全')
    if actual[0] != state:
        raise ValueError(f'王手状態と宣言が不一致 生成 {actual[0]} 期待 {state}')
    for name, a, e in zip(['王手', '取り・成り・回避', '合法手'], actual[1:], [checks, tactical, legal]):
        if sorted(a) != sorted(e):
            raise ValueError(f'{name} が不一致 生成 {a} 期待 {e}')
    return len(legal)


def main():
    """着手ごとに両方の盤面を独立に更新して比較する。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('records', type=Path, nargs='+')
    args = parser.parse_args()
    binary = Path(__file__).resolve().parents[1] / 'build/test-enumerate'
    n = moves = 0
    with subprocess.Popen([binary], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True) as proc:
        try:
            for path in args.records:
                for number, line in enumerate(path.read_text().splitlines(), 1):
                    game = json.loads(line)
                    seq = ['startpos'] + game['opening'].split()
                    seq.extend(m for m, _, _ in game['moves'] if m not in ('resign', 'win'))
                    for ply, m in enumerate(seq):
                        try:
                            pos = Position() if ply == 0 else pos.play(m)
                            print(m, file=proc.stdin, flush=True)
                            moves += compare(pos, proc.stdout.readline())
                            n += 1
                        except ValueError as err:
                            raise ValueError(f'{path} 第{number}局 {ply}手目') from err
        finally:
            proc.stdin.close()
        if proc.wait() != 0:
            raise RuntimeError('照合用エンジンが異常終了')
    print(f'{n}局面、延べ{moves}合法手を照合')


if __name__ == '__main__':
    main()
