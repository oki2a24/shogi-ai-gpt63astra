"""自己対局の再現と、独立審判による全着手の検証。"""
import sys
import subprocess
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'minamo/tests'))
from referee import Position

def check(rows):
    """手番と教師値の書式を検査し、平手から全て再生する。"""
    # why: 生成器の不正な着手や並列数による乱数のずれが学習を汚さないようにする。
    ids=set()
    n=0
    for row in rows:
        game,win,*moves=row.split()
        assert game not in ids and int(win) in (-1,0,1)
        ids.add(game)
        pos=Position()
        for field in moves:
            move,score=field.split(':')
            assert abs(int(score))<=32000
            pos=pos.play(move)
            n+=1
    assert n>0
    print(len(ids),'局',n,'着手を再生')

if __name__=='__main__':
    if len(sys.argv)>1:
        check(sys.stdin)
    else:
        data=[subprocess.check_output(['build/generate','0','4','500',t],text=True) for t in ('1','2')]
        assert data[0]==data[1]
        check(data[0].splitlines())
