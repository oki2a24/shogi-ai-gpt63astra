"""霞同士の通局で時計の繰り越しを含めた往復時間を検査する。"""
from concurrent.futures import ThreadPoolExecutor
from contextlib import ExitStack
from pathlib import Path
import json
import os
import sys
import subprocess
import time

root=Path(os.environ.get('ROOT',Path.cwd().parent))
sys.path.insert(0,str(root/'minamo/tests'))
from match import Position, History

def exchange(p,command,prefix):
    """コマンドを送り目的の応答まで読む。"""
    print(command,file=p.stdin,flush=True)
    for line in p.stdout:
        if line.startswith(prefix):
            return line.split()[1:]
    raise RuntimeError(command)

def test_clock_game(setting):
    """両者の残り時間を独立に更新し、勝敗と全着手を保存する。"""
    # why: 1回だけの応答計測では残り時間が減ったときの連続超過を検出できない。
    initial,inc,extra=setting
    left=[initial,initial]
    pos=Position()
    history=History(pos)
    moves=[]
    rows=[]
    reason='limit'
    with ExitStack() as stack:
        players=[stack.enter_context(subprocess.Popen(['./Kasumi'],stdin=subprocess.PIPE,
                    stdout=subprocess.PIPE,text=True)) for _ in range(2)]
        try:
            for p in players:
                exchange(p,'usi','usiok')
                exchange(p,'setoption name UseBook value false\nusinewgame\nisready','readyok')
            for _ in range(256):
                side=pos.turn
                cmd='position startpos moves '+' '.join(moves)
                cmd+=f'\ngo btime {int(left[0])} wtime {int(left[1])}'
                cmd+=f' binc {inc} winc {inc}' if inc else f' byoyomi {extra}'
                begin=time.monotonic_ns()
                m=exchange(players[side],cmd,'bestmove ')[0]
                elapsed=(time.monotonic_ns()-begin)/1e6
                budget=left[side]+extra
                rows.append([m,round(budget,3),round(elapsed,3)])
                assert elapsed<budget,(setting,side,budget,elapsed)
                if m=='resign':
                    assert pos.lost()
                    reason='no_moves'
                    break
                if m=='win':
                    assert pos.declare()
                    reason='declaration'
                    break
                pos=pos.play(m)
                moves.append(m)
                left[side]=max(0,left[side]-elapsed)+inc
                repeat=history.add(pos)
                if repeat is not None:
                    reason='draw' if repeat=='draw' else 'perpetual'
                    break
        finally:
            for p in players:
                print('quit',file=p.stdin,flush=True)
    return dict(initial=initial,increment=inc,byoyomi=extra,reason=reason,responses=rows)

if __name__=='__main__':
    with ThreadPoolExecutor(3) as pool:
        for g in pool.map(test_clock_game,[(0,0,135),(2500,80,0),(5000,0,0)]):
            print(json.dumps(g),flush=True)
