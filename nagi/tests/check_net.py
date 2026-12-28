"""凪の一手詰め検出を、実戦手とは独立して全応手で検算する。"""
from league import ROOT,match
import json
import subprocess
import sys

def verify(paths):
    """候補検出の誤りを実戦の勝敗とは別に数える。"""
    # why: 危険な手を除外する判断に使うため誤った詰みの断定を防ぐ。
    sequence=[]
    for file in paths:
        for row in open(file):
            g=json.loads(row)
            sequence+=['startpos']+g['opening'].split()
            sequence.extend(m for m,*_ in g['moves'] if m not in ('win','resign'))
    replies=subprocess.check_output([ROOT/'build/check-net'],input=' '.join(sequence),text=True).splitlines()
    assert len(replies)==len(sequence)
    n=0
    for word,m in zip(sequence,replies):
        p=match.Position() if word=='startpos' else p.play(word)
        if m!='-':
            q=p.play(m)
            assert q.checked() and q.lost()
            n+=1
    print(len(sequence),'局面',n,'件の検出が全て合法かつ詰み')
if __name__=='__main__':
    verify(sys.argv[1:])
