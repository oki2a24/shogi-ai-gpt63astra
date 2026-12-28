"""従来の独立審判に凪の評価局面を追加して比較・再検査する。"""
import sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT.parent / p / 'tests') for p in ('minamo','akatsuki')]
import match
import audit
import compare

def key(line):
    """手順前後を取り除いた局面を作る。"""
    pos = match.Position()
    for move in line.split():
        pos = pos.play(move)
    return pos.key()

def test_starts():
    """新規局面は調整時と重なっていないことを要求する。"""
    # why: 手順の違いだけで同一局面を評価用に数えることを防ぐ。
    assert len(match.STARTS)==76 and len(fresh)==24
    known = set(map(key,match.STARTS))
    for i,s in enumerate(fresh,76):
        try:
            k=key(s)
            assert k not in known
            known.add(k)
        except Exception as e:
            raise ValueError((i,s)) from e
    print('旧76局面との重複なし、24局面合法')

if __name__ == '__main__':
    match.STARTS += tuple((ROOT.parent/'ibuki/tests/starts.txt').read_text().splitlines())
    fresh = tuple((ROOT/'tests/starts.txt').read_text().splitlines())
    mode=sys.argv.pop(1)
    if mode=='verify':
        test_starts()
    elif mode=='compare':
        compare.ROOT=ROOT
        compare.verify(sys.argv[1:])
    else:
        match.STARTS += fresh
        audit.STARTS = match.STARTS
        {'play':match.main, 'audit':audit.main}[mode]()
