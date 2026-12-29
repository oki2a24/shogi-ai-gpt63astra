"""教師の再現性と着手の合法性を独立審判で検査する。"""
import subprocess
import sys
import games


def replay(lines):
    """すべての棋譜を盤上に再現する。"""
    # why: 乱択による反則があると実戦と異なる局面を学習してしまう。
    moves=total=0
    for line in lines:
        n,outcome,*steps=line.split()
        assert int(outcome) in (-1,0,1)
        pos=games.match.Position()
        for step in steps:
            m,v=step.split(':')
            pos=pos.play(m)
            assert abs(int(v))<=32000
            moves+=1
        total+=1
    assert total>0
    print(total,'局',moves,'手すべて合法')


def test_generate():
    """並列数で乱数列が変化しないことを確認する。"""
    # why: 生成に使う計算資源が異なる場合にも結果を追試できるようにする。
    def generate(n):
        return subprocess.check_output(['build/generate','9','5','180',str(n)],text=True)
    a=generate(1)
    assert a==generate(3)
    replay(a.splitlines())

if __name__=='__main__':
    replay(sys.stdin) if len(sys.argv)>1 else test_generate()
