"""手作業の定跡を平手から別実装で検査する。"""
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT.parent/'minamo/tests'))
from referee import Position


def verify():
    """全手順を独立した座標差の審判で再生する。"""
    # why: 定跡を作るときに自分の合法手生成器だけで誤記を見逃さないようにする。
    rows = subprocess.check_output([ROOT/'build/opening-test', 'list'], text=True)
    positions = set()
    for row in rows.splitlines():
        pos = Position()
        for m in row.split():
            positions.add(pos.key())
            pos = pos.play(m)
    print('独立審判で定跡を照合', len(positions))


if __name__ == '__main__':
    verify()
