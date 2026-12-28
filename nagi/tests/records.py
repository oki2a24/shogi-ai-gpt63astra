"""自己対局を局番号ごとに検証し、並行順に依存しないことを調べる。"""
from pathlib import Path
import subprocess
import sys
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root.parent/'minamo/tests'))
from referee import Position

def test_generate():
    """並行度を変えても棋譜と評価値に違いがないか調べる。"""
    # why: 前局の履歴や置換表を引き継ぐと学習の再現性が失われる。
    binary=root/'build/self'
    assert binary.is_file(),'生成器が未実装'
    runs=[subprocess.check_output([binary,'10','4','120',str(n)],text=True) for n in (1,3)]
    assert runs[0]==runs[1]
    rows=runs[0].splitlines()
    assert [int(row.split()[0]) for row in rows]==list(range(10,14))
    replay(rows)

def replay(rows):
    """手番や打ち歩詰めなどの反則を別実装で検出する。"""
    # why: 係数を作る前の棋譜自体に規則違反が混ざらないことを確かめる。
    moves=0
    for games,row in enumerate(rows,1):
        _,result,*actions=row.split()
        assert int(result) in (-1,0,1) and 1<=len(actions)<=236
        b=Position()
        for action in actions:
            m,score=action.split(':')
            assert abs(int(score))<=32000
            b=b.play(m)
            moves+=1
    print(games,'局',moves,'手が合法')

if __name__=='__main__':
    if len(sys.argv)>1:
        replay(sys.stdin)
    else:
        test_generate()
