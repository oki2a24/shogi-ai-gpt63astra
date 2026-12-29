from pathlib import Path
import time
from concurrent.futures import ProcessPoolExecutor
import refutations as ref

def test_case(number):
    """先に不詰を確かめられなかった問題を同じ独立審判で長く読む。"""
    # why: 提出版の初回補足試験の対象を固定し、異なる再試行の回答を混ぜずに判定する。
    rows=(ref.events.root/'minamo/tests/endgames.sfen').read_text().splitlines()
    pos=ref.events.match.Position(rows[number-1])
    until=time.monotonic()+6
    proved=set()
    try:
        for depth in range(11):
            if ref.reject(pos,depth,until,proved):
                return number,'不詰確認',depth,len(proved)
    except TimeoutError:pass
    return number,'不詰未確認',depth,len(proved)

if __name__=='__main__':
    targets=[int(line.split()[0]) for line in Path('results/refutations.txt').read_text().splitlines() if ' 不詰未確認 ' in line]
    with ProcessPoolExecutor(max_workers=5) as pool:
        for row in pool.map(test_case,targets):print(*row,flush=True)
