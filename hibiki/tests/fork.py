"""凪に先後とも敗れた117の最初の分岐を固定節点で読み直す。"""
import json
from pathlib import Path
import os
import sys
import arena
sys.path.insert(0,str(arena.repo/'hayate/tests'))
os.environ['ENGINE']=str(arena.here/'Hibiki')
import usi

def test_fork():
    """各実戦手を独立の探索で読み、評価値と主変化を比較する。"""
    # why: 実時間と探索履歴の異なる両対局の判断を同じ条件で比較したい。
    rows=[json.loads(s) for s in Path('results/final-nagi-new.jsonl').read_text().splitlines()]
    rows=[r for r in rows if r['index']==117]
    assert len(rows)==2 and all(r['winner']!=r['candidate'] for r in rows)
    prefix=rows[0]['opening'].split()
    for a,b in zip(*[r['moves'] for r in rows]):
        if a[0]!=b[0]:
            break
        prefix.append(a[0])
    assert a[0]!=b[0]
    print('開始117から',*prefix[len(rows[0]['opening'].split()):])
    for budget in (80000,600000):
        for pick in [a[0],b[0],None]:
            engine=usi.Session()
            engine.setUp()
            try:
                engine.send('setoption name USI_Hash value 64','usinewgame','isready')
                engine.read('readyok')
                suffix=' searchmoves '+pick if pick else ''
                engine.send('position startpos moves '+' '.join(prefix),'go nodes '+str(budget)+suffix)
                result=engine.read('bestmove',10)
                pv=result[-2].split(' pv ')[1].split()
                assert pv[0]==result[-1].split()[1] and (not pick or pv[0]==pick)
                pos=arena.games.match.Position()
                for move in prefix+pv:
                    pos=pos.play(move)
                print(budget,pick or '全候補',result[-2].split(' time ')[0],result[-2].split(' score ')[1])
            finally:
                engine.tearDown()

if __name__=='__main__':
    test_fork()
