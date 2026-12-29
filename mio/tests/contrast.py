"""澪の両敗局で、実戦手と同じ局面の比較相手の手を節点数固定で調べる。"""
import json
import os
import sys
from pathlib import Path
import games
sys.path.insert(0,str(games.base/'hayate/tests'))
import usi

def test_contrast():
    """同局面で先手が選んだ二つの手を等しい節点予算で比べる。"""
    # why: 終盤だけを見ても序盤の駒組みの価値や探索の不安定性が分からない。
    os.environ['ENGINE']=str(games.home/'Mio')
    for index,names in [(100,['nagi','akatsuki']),(110,['akatsuki','hayate'])]:
        opening=games.match.STARTS[index]
        move_set={}
        for name in names:
            path=games.home/'results'/f'final-{name}-new.jsonl'
            records=[g for g in map(json.loads,path.read_text().splitlines()) if g['index']==index]
            assert len(records)==2 and all(g['winner']==1-g['candidate'] for g in records)
            for g in records:
                assert g['opening']==opening and len(opening.split())%2==0
                move_set.setdefault(g['moves'][0][0],[]).append(('澪対'+name) if not g['candidate'] else name)
        for m,sources in move_set.items():
            for budget in [60000,360000]:
                client=usi.Session()
                client.setUp()
                try:
                    client.send('setoption name USI_Hash value 64','usinewgame','isready')
                    client.read('readyok')
                    client.send('position startpos moves '+opening,f'go nodes {budget} searchmoves {m}')
                    lines=client.read('bestmove',10)
                    pv=lines[-2].split(' pv ')[1].split()
                    assert lines[-1].split()[1]==m==pv[0]
                    pos=games.match.Position()
                    for tok in opening.split()+pv:
                        pos=pos.play(tok)
                    f=lines[-2].split()
                    assert int(f[f.index('nodes')+1])<=budget
                    print(index,m,','.join(sources),budget,' '.join(f[1:6]),' '.join(pv))
                finally:
                    client.tearDown()

if __name__=='__main__':
    test_contrast()
