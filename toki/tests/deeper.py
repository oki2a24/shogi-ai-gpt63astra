"""初回の不詰未確認だけを、回答を取り直さずに追試する。"""
from concurrent.futures import ProcessPoolExecutor
import time
import refute

def verify_one(number):
    """王手を尽くした反証が得られたときだけ不詰を記録する。"""
    # why: 処理時間の違いによる問題の入れ替わりを避けるため初回の問題番号を使う。
    sfens=(refute.contest.base/'minamo/tests/endgames.sfen').read_text().splitlines()
    p=refute.contest.ref.Position(sfens[number-1])
    cache=set()
    end=time.monotonic()+12
    try:
        for d in range(12):
            if refute.refutations.reject(p,d,end,cache):
                return number,'不詰確認',d,len(cache)
    except TimeoutError:
        pass
    return number,'未確認',d,len(cache)

if __name__=='__main__':
    records=(refute.contest.here/'results/refute.txt').read_text().splitlines()
    todo=[int(r.split()[0]) for r in records if ' 未確認 ' in r]
    assert len(todo)==9
    with ProcessPoolExecutor(5) as pool:
        for row in pool.map(verify_one,todo):print(*row,flush=True)
