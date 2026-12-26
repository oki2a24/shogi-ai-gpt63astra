"""自己対局の終盤で、USIの詰み解答を独立した将棋規則により検証する。"""
from collections import Counter
from pathlib import Path
import argparse
import subprocess

from referee import Position


def certify(pos, pv, solve, path=(), seen=frozenset()):
    """全ての応手からの詰みを再帰確認し、最長手数と検証した受けの総数を返す。"""
    if not pv or len(pv) % 2 == 0 or len(path) >= 95 or pos.key() in seen:
        raise ValueError(f'未証明の分岐 {path}')
    attack = pos.play(pv[0])
    if not attack.checked() or attack.key() in seen:
        raise ValueError(f'王手以外の手または循環 {path} {pv}')
    # 受けの列挙にはエンジンの合法手生成器を使わない。
    replies = dict(attack.options())
    if not replies:
        if len(pv) != 1:
            raise ValueError('詰みの後に余分な手')
        return 1, 0
    if len(pv) == 1 or pv[1] not in replies:
        raise ValueError(f'受けの誤り {path} {pv}')
    visited = seen | {pos.key(), attack.key()}
    longest = count = 0
    for move, child in replies.items():
        prefix = path + (pv[0], move)
        # 代表手順を外れたら、その局面で攻方に再度解答を求める。
        line = pv[2:] if move == pv[1] else solve(prefix)
        depth, alternatives = certify(child, line, solve, prefix, visited)
        longest = max(longest, 2+depth)
        count += 1+alternatives
    return longest, count


def main():
    """詰みを報告した局面のみを証明し、不詰・未決着の件数も分けて表示する。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('engine', type=Path)
    parser.add_argument('--ms', type=int, default=100)
    args = parser.parse_args()
    stats = Counter()
    defenses = longest = 0
    samples = Path(__file__).with_suffix('.sfen').read_text().splitlines()
    with subprocess.Popen([args.engine.resolve()], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          text=True) as proc:
        def ask(command, prefix):
            print(command, file=proc.stdin, flush=True)
            for line in proc.stdout:
                if 'invalid position' in line:
                    raise ValueError(command)
                if line.startswith(prefix):
                    return line.split()[1:]
            raise RuntimeError('エンジンが終了')

        def solve(path):
            moves = ' moves '+' '.join(path) if path else ''
            ms = max(1000, args.ms) if path else args.ms
            return ask(f'position sfen {sfen}{moves}\ngo mate {ms}', 'checkmate ')

        try:
            ask('usi', 'usiok')
            ask('isready', 'readyok')
            for sfen in samples:
                line = solve(())
                if line in (['nomate'], ['timeout']):
                    stats[line[0]] += 1
                    continue
                depth, n = certify(Position(sfen), line, solve)
                defenses += n
                longest = max(longest, depth)
                stats['verified'] += 1
        finally:
            if proc.poll() is None:
                print('quit', file=proc.stdin, flush=True)
    print(dict(stats), f'確認した応手 {defenses}、最長 {longest} 手')


if __name__ == '__main__':
    main()
