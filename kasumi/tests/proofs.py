"""同じ問題の追試で詰みと不詰の両方向を独立に確認する。"""
import os
from pathlib import Path
import time
import sys
from collections import Counter
root=Path(os.environ.get('ROOT',Path.cwd().parent))
sys.path.insert(0,str(root/'saku/tests'))
import refutations
sys.path.insert(0,str(root/'minamo/tests'))
import endgames

def test_proofs():
    """全応手の詰みと全王手の反証を、時間切れと分けて記録する。"""
    # why: 代表手順だけを再現しても別の逃げ方や別の王手は検査できない。
    os.environ['ENGINE']=str(Path('Kasumi').resolve())
    client=refutations.usi.Session()
    client.setUp()
    stats=Counter()
    try:
        for i,sfen in enumerate((root/'minamo/tests/endgames.sfen').read_text().splitlines(),1):
            def solve(path):
                """代表手順を外れたら同じ問題の続きから問い合わせる。"""
                client.send('position sfen '+sfen+(' moves '+' '.join(path) if path else ''),
                            'go mate '+('3000' if path else '500'))
                return client.read('checkmate',5)[-1].split()[1:]
            answer=solve(())
            pos=endgames.Position(sfen)
            if answer==['timeout']:
                tag='時間切れ'
            elif answer==['nomate']:
                tag='不詰未確認'
                until=time.monotonic()+4
                seen=set()
                try:
                    for n in range(10):
                        if refutations.reject(pos,n,until,seen):
                            tag='不詰確認'
                            break
                except TimeoutError:
                    pass
            else:
                depth,replies=endgames.certify(pos,answer,solve)
                tag='詰み確認'
                print(depth,replies,end=' ')
            print(i,tag,*answer,flush=True)
            stats[tag]+=1
        assert sum(stats.values())==60
        print(stats)
    finally:
        client.tearDown()

if __name__=='__main__':
    test_proofs()
