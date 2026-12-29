"""既存の独立審判で過去112局面と響専用局面を扱う。"""
import os
import sys
from pathlib import Path
here=Path(__file__).resolve().parents[1]
repo=Path(os.getenv('BASE',here.parent))
sys.path.insert(0,str(repo/'mio/tests'))
import games

starts=games.match.STARTS+tuple((here/'tests/positions.txt').read_text().splitlines())
games.match.STARTS=games.audit.STARTS=starts
games.compare.ROOT=here

def test_unique():
    """新規12局面を盤面、手番、持駒で比較する。"""
    # why: 手順前後によって既存の調整局面が混入するのを防ぐ。
    seen=set()
    assert len(starts)==124
    for n,line in enumerate(starts):
        p=games.match.Position()
        for m in line.split():
            p=p.play(m)
        if n>=112:
            assert p.key() not in seen,n
        seen.add(p.key())
    print('新規12局面合法、重複なし')

if __name__=='__main__':
    command=sys.argv.pop(1)
    if command=='compare':
        games.compare.verify(sys.argv[1:])
    else:
        {'play':games.match.main,'audit':games.audit.main,'test':test_unique}[command]()
