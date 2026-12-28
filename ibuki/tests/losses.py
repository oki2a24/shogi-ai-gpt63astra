"""伊吹が両相手・両手番で落とした開始61の連続王手と、詰みを証明できる区間を分ける。"""
import json
import os
from pathlib import Path
import sys

ROOT=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(ROOT.parent/'hayate/tests'),str(ROOT.parent/'minamo/tests')]
from endgames import certify
from referee import Position
from usi import Session

def inspect(opp,game,client):
    """独立審判で再生し、王手開始地点と終局間際からの全応手を確認する。"""
    # why: 実戦で王手が続いても別の受けで手順が変わる可能性がある。
    assert game['reason']=='no_moves' and game['winner']==1-game['candidate']
    seq=game['opening'].split()+[m[0] for m in game['moves'][:-1]]
    states=[Position()]
    for m in seq:
        states.append(states[-1].play(m))
    end=len(seq)
    assert states[-1].lost() and states[-1].checked()
    first=end
    while first>=3 and states[first-2].checked():
        first-=2
    print(opp,game['candidate'],'最終着手',end,'連続王手開始',first,'直前',seq[first-2],flush=True)
    for ply in sorted({first,max(first,end-4)}):
        def ask(path):
            """実戦とは異なる受けも、そこから改めて解かせる。"""
            client.send('position startpos moves '+' '.join(seq[:ply-1]+list(path)),'go mate 500')
            return client.read('checkmate',2)[-1].split()[1:]
        line=ask(())
        if line[0] in ('nomate','timeout'):
            print(ply,'手目',line[0])
        else:
            length,checks=certify(states[ply-1],line,ask)
            print(ply,'手目から',length,'手以内',checks,'応手',*line)

if __name__=='__main__':
    os.environ.setdefault('ENGINE',str(ROOT/'Ibuki'))
    client=Session()
    client.setUp()
    try:
        for opponent in ('akatsuki','hayate'):
            rows=(ROOT/f'results/final-{opponent}-300.jsonl').read_text().splitlines()
            games=[g for g in map(json.loads,rows) if g['index']==61]
            assert sorted(g['candidate'] for g in games)==[0,1]
            for game in games:
                inspect(opponent,game,client)
    finally:
        client.tearDown()
