"""既存の独立審判へ朔の開始局面を追加する。"""
from pathlib import Path
import sys
import os
home=Path(__file__).resolve().parents[1]
root=Path(os.environ.get('BASE',home.parent))
sys.path.insert(0,str(root/'hibiki/tests'))
import arena
match=arena.games.match
audit=arena.games.audit
compare=arena.games.compare
compare.ROOT=home

def attach():
    """過去の開始番号を変えずに検査局面を登録する。"""
    extra=(home/'tests/starts.txt').read_text().splitlines()
    match.STARTS=audit.STARTS=arena.starts+tuple(extra)

def test_starts():
    """新規局面が過去の局面に合流せず、先後とも合法手があることを確かめる。"""
    # why: 単なる手順前後を別の評価局面として二重に数えない。
    assert len(match.STARTS)==138
    keys=set()
    for i,row in enumerate(match.STARTS):
        state=match.Position()
        for word in row.split():
            try: state=state.play(word)
            except Exception: print(i,word);raise
        if i>=124:
            assert state.key() not in keys and not state.lost(),i
        keys.add(state.key())
    print('新規14局面を過去124局面と照合')

attach()
if __name__=='__main__':
    task=sys.argv.pop(1)
    if task=='compare':compare.verify(sys.argv[1:])
    else:{'audit':audit.main,'test':test_starts,'play':match.main}[task]()
