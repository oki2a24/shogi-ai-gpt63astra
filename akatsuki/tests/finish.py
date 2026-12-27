"""提出版の敗戦を再生し、終盤の王手と全応手から詰みを検証する。"""
import json
import os
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
os.environ.setdefault('ENGINE', str(ROOT/'Akatsuki'))
sys.path[:0] = [str(ROOT.parent/'minamo/tests'), str(ROOT.parent/'hayate/tests')]
from endgames import certify
from referee import Position
from usi import Session


def investigate(index, side, ply):
    """実戦での最終連続王手と、指定した手番から証明できた詰みを区別する。"""
    # why: 実戦で詰んだことだけから、途中の全応手に詰みがあったとは断定できない。
    rows = (ROOT/'results/final-hayate-300.jsonl').read_text().splitlines()
    game = next(g for g in map(json.loads, rows)
                if g['index'] == index and g['candidate'] == side)
    assert game['winner'] == 1-side and game['reason'] == 'no_moves'
    seq = game['opening'].split()+[m for m, *_ in game['moves'][:-1]]
    pos = Position()
    checks = []
    for i, move in enumerate(seq):
        if i == ply-1:
            before = pos
        pos = pos.play(move)
        checks.append(pos.checked())
    assert pos.lost() and checks[-1] and before.turn != side
    start = len(seq)
    while start > 2 and checks[start-3]:
        start -= 2
    print('開始番号', index, '暁の手番', side, '実戦の連続王手開始', start, '手目',
          (len(seq)-start)//2+1, '回')
    client = Session()
    client.setUp()

    def solve(path):
        """代表手順から外れた応手にも独立した局面から再度解答を求める。"""
        request = 'position startpos moves '+' '.join(seq[:ply-1]+list(path))
        client.send(request, 'go mate 2000')
        return client.read('checkmate', 5)[-1].split()[1:]

    try:
        pv = solve(())
        length, replies = certify(before, pv, solve)
        print(ply, '手目から', length, '手以内、検証した応手', replies, '代表手順', *pv)
    finally:
        client.tearDown()


if __name__ == '__main__':
    investigate(31, 0, 122)
    investigate(43, 1, 179)
