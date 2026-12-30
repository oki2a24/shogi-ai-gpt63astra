"""自己対局の再現性と着手の合法性を検証する。"""
import contest
import subprocess
import sys

def replay(rows):
    """独立実装で手順を最後まで再生する。"""
    # why: 持駒の不整合や非合法な乱択手が教師になるのを防ぐ。
    games=moves=0
    for row in rows:
        seq=row.split()
        assert seq[1] in ('-1','0','1')
        pos=contest.ref.Position()
        for token in seq[2:]:
            pos=pos.play(token.split(':')[0])
            moves+=1
        games+=1
    print(games,'局',moves,'手が合法')

def test_parallel():
    """同じ4局を異なる並列度で生成する。"""
    # why: スレッドの実行順序で学習データや局の分割が変わらないことを確かめる。
    def run(n):
        return subprocess.check_output(['build/self','0','4','260',str(n)],text=True)
    one=run(1)
    assert one==run(3) and len(one.splitlines())==4
    replay(one.splitlines())

if __name__=='__main__':
    if len(sys.argv)>1:replay(sys.stdin)
    else:test_parallel()
