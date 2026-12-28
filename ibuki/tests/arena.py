"""独立審判の対局・集計・全手照合を、事前に固定した局面で行う。"""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT.parent / 'minamo/tests'))
import match
import audit
sys.path.insert(0, str(ROOT.parent / 'akatsuki/tests'))
import compare

def position(line):
    """平手から独立に再生し、手順前後を区別しない局面を得る。"""
    p = match.Position()
    for m in line.split():
        p = p.play(m)
    return p.key()

def verify():
    """評価専用の手順に反則や過去の開始局面の重複がないか確認する。"""
    # why: 同じ局面での調整と評価を避ける。平手だけは定跡検査用に許す。
    used = {position(s) for s in match.STARTS}
    new = [position(s) for s in fresh]
    assert len(new) >= 24 and len(set(new)) == len(new)
    assert not set(new) & used
    print(len(new), '新規開始局面')

if __name__ == '__main__':
    mode = sys.argv.pop(1)
    fresh = (ROOT / 'tests/starts.txt').read_text().splitlines()
    if mode == 'verify':
        verify()
    elif mode == 'compare':
        compare.ROOT = ROOT
        compare.verify(sys.argv[1:])
    else:
        match.STARTS += tuple(fresh)
        audit.STARTS = match.STARTS
        {'play': match.main, 'audit': audit.main}[mode]()
