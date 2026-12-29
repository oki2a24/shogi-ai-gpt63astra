"""学習用棋譜を独立実装で再生する。"""
import events
import subprocess
import sys
from collections import Counter

def replay(lines):
    """全ての記録で手番と着手を検査する。"""
    # why: 生成時の反則や重複番号による学習の偏りを防ぐ。
    count=0
    ids=set()
    summary=Counter()
    for line in lines:
        i,r,*seq=line.split()
        assert int(r) in (-1,0,1) and i not in ids
        summary[r]+=1
        ids.add(i)
        b=events.match.Position()
        for token in seq:
            move,cp=token.split('/')
            assert abs(int(cp))<=32000
            b=b.play(move)
            count+=1
    assert ids
    print(len(ids),'局',count,'手',dict(summary))

def test_seed():
    """単一実行と並行実行で棋譜を比較する。"""
    # why: スレッド間で対局の履歴が混ざると再現性が失われる。
    def produce(n):
        return subprocess.check_output(['build/games','808','8','180',str(n)],text=True)
    one=produce(1)
    assert one==produce(3)
    replay(one.splitlines())

if __name__=='__main__':
    if len(sys.argv)>1:replay(sys.stdin)
    else:test_seed()
