"""第1・3世代の中間係数を同じ特徴番号で求める。"""
from pathlib import Path

def load(name):
    """C++用の整数リストを復元する。"""
    return list(map(int,Path('src/'+name+'.inc').read_text().replace(',',' ').split()))

a,b=load('first'),load('third')
assert len(a)==len(b)==8192
print(*(round((x+y)/2) for x,y in zip(a,b)))
