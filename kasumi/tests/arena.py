"""既存の独立審判に先後交替の対局を依頼する。"""
import sys
import os
import json
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor

root = Path(os.environ.get('ROOT', Path.cwd().parent))
sys.path.insert(0, str(root/'toki/tests'))
import contest

ref = contest.ref
binary, name, start, pairs, ms, margin, book, workers = sys.argv[1:]
start, pairs, ms, margin, book, workers = map(int,(start,pairs,ms,margin,book,workers))

def game(i):
    """毎局プロセスを作り直して、各局面を両方の手番で検証する。"""
    n = start+i//2
    with ref.engine(Path(binary).resolve(),ms,book,margin) as a, ref.engine(root/name.lower()/name,ms,book,margin) as b:
        result = ref.play_game((b,a) if i%2 else (a,b),ref.STARTS[n],ms,256)
    result.update(candidate=i%2, index=n, overhead=margin, book=bool(book))
    return result

with ThreadPoolExecutor(workers) as pool:
    for result in pool.map(game, range(pairs*2)):
        print(json.dumps(result),flush=True)
