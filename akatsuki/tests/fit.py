"""小規模な自己対局による学習器の入出力検査。"""
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def check():
    """検証用対局の結果を変えても学習済み係数は変わらないことを調べる。"""
    # why: 検証時に結果を参照して重みを更新すると、予測性能を過大評価してしまう。
    rows = subprocess.check_output([ROOT/'build/games', '0', '10', '200', '2'], text=True).splitlines()
    args = [ROOT/'build/fit', '2']
    original = subprocess.check_output(args, input='\n'.join(rows), text=True, stderr=subprocess.PIPE)
    numbers = [int(x) for x in original.replace('\n', '').strip(',').split(',') if x]
    assert len(numbers) == 4096 and any(numbers)
    cells = rows[-1].split()
    assert cells[0] == '9'
    cells[1] = '1' if cells[1] != '1' else '-1'
    rows[-1] = ' '.join(cells)
    assert original == subprocess.check_output(args, input='\n'.join(rows), text=True,
                                               stderr=subprocess.PIPE)
    assert subprocess.run(args, input='1 1 7g7a,1\n', text=True, stderr=subprocess.PIPE).returncode


if __name__ == '__main__':
    check()
