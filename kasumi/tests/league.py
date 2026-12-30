"""提出版の戦型、先後、条件を固定し、1局ごとに記録する。"""
from pathlib import Path
import sys
import os
import json
from concurrent.futures import ThreadPoolExecutor, as_completed
root=Path(os.environ.get('ROOT',Path.cwd().parent))
sys.path.insert(0,str(root/'toki/tests'))
import contest
ref=contest.ref
names='Saku Nagi Hibiki Ibuki Akatsuki Mio Hayate Toki Minamo Kohaku'.split()
suffixes=[
    '5i6h 3c3d 2e2d 2c2d','4i5h 4a5b 9g9f 9c9d','7b7c 4i4h 5a4b',
    '7a7b 3i3h 7c7d','5i6i 5a4a 3i4h 6b5c','7d7f 8f8d 6i7h',
    '4i5h 9c9d 9g9f 5c5d','6b5c 5f5e 5d5e 5h5e','3i3h 7a7b 3g3f 7c7d',
    '7a7b 6h6g 4b4c','6h6g 4a5b 4i5h 9c9d','9g9f 3a4b 4h5g 4b3c']
starts=ref.STARTS+tuple(ref.STARTS[138+i]+' '+s for i,s in enumerate(suffixes))

def schedule():
    """長い条件を先に投入し、主試験を局面順に交互に進める。"""
    for tag,ms,book,n in [('long',650,True,2),('on',340,True,3),('off',340,False,3)]:
        for j in range(2*n):
            yield 'Saku',tag,j//2,j%2,ms,book
    for j in range(24):
        for name in names:
            yield name,'main',150+j//2,j%2,235,False

def test_plan():
    """全手順の合法性、従来の局面との重複と先後対称性を確認する。"""
    # why: 違う手順で同じ局面に至ると比較が一戦型に偏る。
    seen=set()
    for i,line in enumerate(starts):
        p=ref.Position()
        for m in line.split():
            p=p.play(m)
        if i>=150:
            assert p.key() not in seen and not p.lost(),i
        seen.add(p.key())
    specs=set(schedule())
    assert len(specs)==256
    for name,tag,i,c,ms,b in specs:
        assert (name,tag,i,1-c,ms,b) in specs
        assert i not in range(50,56)
    print(len(specs),'局',len(starts),'開始手順')

def play(spec):
    """独立審判と毎局新しい2プロセスを使用する。"""
    name,tag,i,c,ms,b=spec
    with ref.engine(Path('Kasumi').resolve(),ms,b,130) as a,ref.engine(root/name.lower()/name,ms,b,130) as opponent:
        g=ref.play_game((opponent,a) if c else (a,opponent),starts[i],ms,256)
    g.update(candidate=c,index=i,overhead=130,book=b)
    return g

if __name__=='__main__':
    test_plan()
    if sys.argv[1:]==['run']:
        assert not list(Path('results').glob('final-*.jsonl'))
        with ThreadPoolExecutor(8) as pool:
            tasks={pool.submit(play,s):s for s in schedule()}
            for future in as_completed(tasks):
                name,tag,*_=tasks[future]
                with open(f'results/final-{name.lower()}-{tag}.jsonl','a') as f:
                    print(json.dumps(future.result()),file=f)
