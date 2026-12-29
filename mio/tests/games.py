"""独立審判の既存100局面を調整専用にし、今回の試験を追加する。"""
from pathlib import Path
import os
import sys

home = Path(__file__).resolve().parents[1]
base = Path(os.getenv('BASE', home.parent))
sys.path[:0] = [str(base / x / 'tests') for x in ('minamo','akatsuki')]
import match
import compare
import audit

for path in [base/'ibuki/tests/starts.txt',base/'nagi/tests/starts.txt',home/'tests/openings']:
    match.STARTS += tuple(path.read_text().splitlines())
audit.STARTS = match.STARTS
compare.ROOT = home

def test_positions():
    """調整と最終比較の局面を手順前後も含め分離する。"""
    # why: 同じ局面で評価を繰り返すと戦型の偏りを見逃す。
    keys=set()
    assert len(match.STARTS)==112
    for i,line in enumerate(match.STARTS):
        pos=match.Position()
        for move in line.split():
            pos=pos.play(move)
        if i>=100:
            assert pos.key() not in keys,i
        keys.add(pos.key())
    print('新規12局面、重複なし')

if __name__ == '__main__':
    mode=sys.argv.pop(1)
    if mode=='compare':
        compare.verify(sys.argv[1:])
    else:
        {'test':test_positions,'play':match.main,'audit':audit.main}[mode]()
