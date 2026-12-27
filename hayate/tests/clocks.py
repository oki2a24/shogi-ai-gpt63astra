"""将棋GUIと同じように双方の時計を更新し、疾風同士で対局する。"""
from pathlib import Path
import math
import sys
import time
import unittest

import usi

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'minamo/tests'))
from match import History
from referee import Position


class Clocks(unittest.TestCase):
    """固定時間以外の持ち時間を外部時計と独立した将棋の審判で検査する。"""

    def play(self, initial, byoyomi=0, increment=0):
        """対局ごとに新しく起動し、手を返すまでに実際に消費した時間だけを差し引く。"""
        players = (usi.Session(), usi.Session())
        for player in players:
            player.setUp()
            self.addCleanup(player.tearDown)
        pos = Position()
        history = History(pos)
        moves = []
        remaining = [initial, initial]
        margins = []
        overtime = 0
        for _ in range(180):
            side = pos.turn
            clock = f'go btime {remaining[0]} wtime {remaining[1]}'
            if byoyomi:
                clock += f' byoyomi {byoyomi}'
            elif increment:
                clock += f' binc {increment} winc {increment}'
            actor = players[side]
            allowance = remaining[side]+byoyomi
            request = 'position startpos' + (' moves '+' '.join(moves) if moves else '')
            start = time.monotonic_ns()
            actor.send(request, clock)
            result = actor.read('bestmove', allowance/1000 + .5)
            elapsed = (time.monotonic_ns()-start)/1e6
            move = result[-1].split()[1]
            self.assertLess(elapsed, allowance, (len(moves), clock, move))
            self.assertFalse(any('invalid' in line for line in result))
            margins.append(allowance-elapsed)
            if elapsed > remaining[side]:
                overtime += 1
            remaining[side] = max(0, remaining[side]-math.ceil(elapsed))+increment
            if move == 'resign':
                self.assertTrue(pos.lost())
                break
            if move == 'win':
                self.assertTrue(pos.declare())
                break
            pos = pos.play(move)
            moves.append(move)
            if history.add(pos) is not None:
                break
        self.assertGreater(len(margins), 10)
        if byoyomi:
            self.assertGreater(overtime, 0)
        print(f'初期{initial}ms 秒読み{byoyomi}ms 加算{increment}ms '
              f'{len(margins)}応答 最小余裕{min(margins):.3f}ms 秒読み使用{overtime}回')

    def test_byoyomi(self):
        """残り時間がゼロになっても秒読みで継続する。"""
        # why: 秒読み時間を残高に繰り入れると二手目以降で時間切れになり得る。
        self.play(600, byoyomi=180)

    def test_increment(self):
        """指し終わってから一定量が加算される時計で対局する。"""
        # why: 次回の加算分を前借りしてしまわないことを対局全体で確認する。
        self.play(1200, increment=100)

    def test_sudden_death(self):
        """加算も秒読みもない時計で対局する。"""
        # why: 終盤に残り時間が少なくなっても合法手を期限までに返す必要がある。
        self.play(5000)


if __name__ == '__main__':
    unittest.main()
