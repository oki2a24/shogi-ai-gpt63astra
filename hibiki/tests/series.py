"""提出版の条件を固定して対局する。既存の結果を上書きしない。"""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess
import sys
import arena

main=('Nagi','Ibuki','Akatsuki','Mio','Hayate')
extra=('Minamo','Kohaku')
matrix=(('new',112,12,230,False),('230-off',96,2,230,False),
        ('230-on',96,2,230,True),('350-off',96,2,350,False),('350-on',96,2,350,True))

def schedule(name):
    """比較対象ごとに開始局面と時間、定跡使用を固定する。"""
    if name=='Nagi':
        return matrix+(('1000-on',98,2,1000,True),)
    return matrix if name in main else (('new',112,4,230,False),)

def play(name):
    """同一相手との先後交替を2局並行で進め、補足の1秒戦は4局並行とする。"""
    for kind,offset,pairs,ms,book in schedule(name):
        tag='final-'+name.lower()+'-'+kind
        result=Path('results',tag+'.jsonl')
        cmd=[sys.executable,'tests/arena.py','play','./Hibiki',arena.repo/name.lower()/name,
             '--ms',str(ms),'--overhead','110','--offset',str(offset),'--pairs',str(pairs),'--workers','4' if ms==1000 else '2']
        if not book:
            cmd.append('--no-book')
        with result.open('x') as out, Path('build',tag+'.log').open('w') as err:
            subprocess.run(cmd,stdout=out,stderr=err,check=True)
        subprocess.run([sys.executable,'tests/arena.py','audit',result],check=True)

if __name__=='__main__':
    with ThreadPoolExecutor(max_workers=5) as pool:
        list(pool.map(play,main+extra))
