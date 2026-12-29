"""学習用の対局を独立審判で検査する。"""
import arena
import subprocess
import sys

def verify(source):
    """自己対局の着手を先頭から照合する。"""
    # why: 早期終了した棋譜の途中に反則があれば学習対象にできない。
    seen=set()
    plies=0
    for row in source:
        index,verdict,*seq=row.split()
        assert index not in seen and int(verdict) in [-1,0,1]
        seen.add(index)
        pos=arena.games.match.Position()
        for token in seq:
            move,value=token.split(':')
            assert abs(int(value))<=32000
            pos=pos.play(move)
            plies+=1
    assert len(seen)
    print(len(seen),'局',plies,'手を再生')

def test_repeat():
    """異なる並列数で同じ棋譜を生成できることを調べる。"""
    # why: スレッドごとの学習履歴が別の対局に漏れると係数の再現ができない。
    def run(n):
        return subprocess.check_output(['build/self','126','7','160',str(n)],text=True)
    s=run(2)
    assert s==run(1)
    verify(s.splitlines())

if __name__=='__main__':
    verify(sys.stdin) if len(sys.argv)>1 else test_repeat()
