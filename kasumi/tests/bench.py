"""平手と調整戦の局面を固定節点で測り、選択手も独立審判で確認する。"""
import sys
import os
import json
from pathlib import Path
from subprocess import Popen,PIPE
root=Path(os.environ.get('ROOT',Path.cwd().parent))
sys.path.insert(0,str(root/'minamo/tests'))
from referee import Position
game=json.loads(open('results/tune-base.jsonl').readline())
for n in [-1,0,12,24,36,48,60,72]:
    seq=[] if n<0 else game['opening'].split()+[m for m,t,d in game['moves'][:n]]
    pos=Position()
    for m in seq:
        pos=pos.play(m)
    with Popen([sys.argv[1]],stdin=PIPE,stdout=PIPE,text=True) as p:
        print('position startpos moves',' '.join(seq),'\ngo nodes 100000',file=p.stdin,flush=True)
        for line in p.stdout:
            if line.startswith('info depth'):
                info=line.strip()
            elif line.startswith('bestmove'):
                pos.play(line.split()[1])
                print(n,info)
                break
        print('quit',file=p.stdin,flush=True)
