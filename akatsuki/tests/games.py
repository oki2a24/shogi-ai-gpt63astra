"""暁の自己対局を独立審判で再生し、対局番号から再現できるか試す。"""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT.parent / 'minamo/tests'))
from referee import Position


def sample(a, n, jobs):
    """節点数を固定して並行生成する。"""
    return subprocess.check_output([ROOT/'build/games', str(a), str(n), '240', str(jobs)],
                                   text=True).splitlines()


def verify():
    """並列数と出力範囲で対局内容が変化しないことを確認する。"""
    # why: 学習・検証の分離は、分割生成でも同じ対局番号に同じ対局を割り当てることが前提。
    records = sample(40, 4, 2)
    assert len(records) == 4
    assert records[2:] == sample(42, 2, 1)
    for number, row in enumerate(records, 40):
        game, result, *moves = row.split()
        assert int(game) == number and int(result) in (-1, 0, 1) and len(moves) >= 10
        pos = Position()
        for item in moves:
            move, score = item.split(',')
            assert abs(int(score)) <= 30000
            pos = pos.play(move)
    print('自己対局の合法性・再現性 OK')


if __name__ == '__main__':
    verify()
