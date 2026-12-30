"""自己対局の指し手整数をUSIへ変換して独立審判で全局再生する。"""
import os
import sys
from pathlib import Path
from collections import Counter
sys.path.insert(0,str(Path(os.environ.get('ROOT',Path.cwd().parent))/'minamo/tests'))
from referee import Position

def square(n):
    """壁を除いて先手から見た筋と段に変換する。"""
    row,file=divmod(n,11)
    return str(10-file)+chr(95+row)

def usi(m):
    """盤上の移動と駒打ちを分け、成りを復元する。"""
    a,x=m>>8&255,m&255
    return (' PLNSGBR'[a]+'*' if a<8 else square(a))+square(x)+('+' if m&65536 else '')

for start,total in [(0,12000),(12000,12000),(24000,8800)]:
    games=Counter()
    moves=0
    for i,line in enumerate(open('build/data'+str(start))):
        index,result,*record=map(int,line.split())
        assert index==start+i and len(record)%2==0 and result in (-1,0,1)
        games[result]+=1
        pos=Position()
        for m in record[::2]:
            pos=pos.play(usi(m))
            moves+=1
    assert sum(games.values())==total
    print(start,total,games,moves,flush=True)
