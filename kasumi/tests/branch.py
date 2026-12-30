"""先後とも負けた相掛かりの分岐を、初期状態・固定節点で調べる。"""
import json
import os
from pathlib import Path
import sys
import subprocess
root=Path(os.environ.get('ROOT',Path.cwd().parent))
sys.path.insert(0,str(root/'minamo/tests'))
from referee import Position

def test_branch():
    """同じ開始局面で自由選択と初手限定の探索結果を記録する。"""
    # why: 実戦での分岐が探索量で変化するのかを局面以外の履歴から切り離す。
    games=sorted((g for g in map(json.loads,open('results/final-saku-main.jsonl'))
                  if g['index']==150),key=lambda g:g['candidate'])
    assert len(games)==2 and all(g['candidate']!=g['winner'] for g in games)
    opening=games[0]['opening']
    for n in (50000,250000,1000000,3000000):
        for first in ['',games[0]['moves'][0][0],games[1]['moves'][0][0]]:
            with subprocess.Popen(['./Kasumi'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True) as p:
                print('setoption name UseBook value false\nposition startpos moves',opening,
                      '\ngo nodes',n,'searchmoves '+first if first else '',file=p.stdin,flush=True)
                for line in p.stdout:
                    if line.startswith('info depth'):
                        last=line.strip()
                    if line.startswith('bestmove'):
                        assert not first or line.split()[1]==first
                        break
                print('quit',file=p.stdin,flush=True)
                pos=Position()
                for word in (opening+' '+last.split(' pv ')[1]).split():
                    pos=pos.play(word)
                assert int(last.split(' nodes ')[1].split()[0])<=n
                print(n,first or 'free',last,flush=True)

if __name__=='__main__':
    test_branch()
