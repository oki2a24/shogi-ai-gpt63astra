"""提出棋譜を独立審判で再生し、各手の前で全合法手集合を照合する。"""
from pathlib import Path
import os
import json
import sys
import subprocess
root = Path(os.environ.get('ROOT', Path.cwd().parent))
sys.path.insert(0,str(root/'minamo/tests'))
from match import Position, History

p = subprocess.Popen(['./Kasumi'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
count = moves = games = 0

def compare(pos):
    """余分な手、欠落した手、重複のすべてを検出する。"""
    global count,moves
    print('legal',file=p.stdin,flush=True)
    words = p.stdout.readline().split()
    assert words[0]=='legal', words
    expected = sorted(m for m,q in pos.options())
    assert sorted(words[1:])==expected,(count,set(expected)^set(words[1:]))
    count+=1
    moves+=len(expected)

try:
    for file in sys.argv[1:]:
        for line in open(file):
            g=json.loads(line)
            seq=g['opening'].split()
            pos=Position()
            h=History(pos)
            for m in seq:
                pos=pos.play(m)
                assert h.add(pos) is None
            for m,ms,depth in g['moves']:
                print('position startpos moves',' '.join(seq),file=p.stdin)
                compare(pos)
                if ms>=g['ms']:
                    assert g['reason']=='time'
                    break
                if m=='resign':
                    assert pos.lost() or g['reason']=='resign'
                    break
                if m=='win':
                    assert pos.declare()
                    break
                pos=pos.play(m)
                r=h.add(pos)
                if r is not None:
                    assert g['reason'] in ('draw','perpetual')
                seq.append(m)
            games+=1
    print(games,count,moves)
finally:
    print('quit',file=p.stdin,flush=True)
    p.wait(timeout=4)
