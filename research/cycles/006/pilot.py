"""響の3案を順に予備判定し、全16局が揃った案の再投入を防ぐ。"""
from pathlib import Path
import argparse
import json
import subprocess
import sys

here = Path(__file__).resolve().parent
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('work', type=Path)
parser.add_argument('--resume', action='store_true')
args = parser.parse_args()
for variant, first in [('A',298), ('B',306), ('AB',314)]:
    folder = here/variant
    record = folder/'games.jsonl'
    if args.resume:
        folder.mkdir(exist_ok=True)
    count = len(record.read_text().splitlines()) if record.exists() else 0
    games = max(0,16-count) if args.resume else 0
    binary = args.work/variant/'hibiki/Hibiki'
    print(variant, flush=True)
    subprocess.run([sys.executable,'-B',here.parent/'release.py','--trial',folder,
                    '--candidate',binary,'--name','Hibiki 1.1','--first',str(first),
                    '--games',str(games)],check=True)
    if not record.exists():
        break
    saved = list(map(json.loads,record.read_text().splitlines()))
    if len(saved) != 16 or any(g['reason'] in ('illegal','time','timeout','perpetual') for g in saved):
        raise SystemExit('未完または異常あり。棋譜を確認する')
