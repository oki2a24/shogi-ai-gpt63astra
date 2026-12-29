"""各相手について主試験と同じ2局面での4条件を順に行う。"""
import concurrent.futures
import subprocess
import sys
from pathlib import Path
from games import base, home

def run(name):
    """相手ごとに最大2局ずつ進め、条件別のファイルを保存する。"""
    for label,start,n,ms,book in [('new',100,12,230,False),('short-off',96,2,230,False),
                                  ('short-on',96,2,230,True),('long-off',96,2,350,False),
                                  ('long-on',96,2,350,True)]:
        args=[sys.executable,str(home/'tests/games.py'),'play',str(home/'Mio'),
              str(base/name/name.capitalize()),'--ms',str(ms),'--overhead','100',
              '--workers','2','--pairs',str(n),'--offset',str(start)]
        if not book:
            args.append('--no-book')
        file=dest/f'final-{name}-{label}.jsonl'
        with file.open('x') as log:
            subprocess.run(args,stdout=log,check=True)
        print(file,flush=True)

if __name__=='__main__':
    dest=Path(sys.argv[1])
    dest.mkdir(exist_ok=True)
    with concurrent.futures.ThreadPoolExecutor(4) as workers:
        list(workers.map(run,['nagi','ibuki','akatsuki','hayate']))
