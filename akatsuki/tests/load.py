"""同時に複数のUSIプロセスを動かし、締め切りとstopの応答を外部から測る。"""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from statistics import median
import os
import sys
from threading import Barrier
import time

ROOT = Path(__file__).resolve().parents[1]
os.environ.setdefault('ENGINE', str(ROOT/'Akatsuki'))
sys.path.insert(0, str(ROOT.parent/'hayate/tests'))
sys.path.insert(0, str(ROOT.parent/'minamo/tests'))
import usi as client
from match import STARTS
from referee import Position


def measure(workers, rounds):
    """全プロセスの思考を同期し、定跡の即答を避けて通信時間も含める。"""
    # why: 単独試験では見えないOSの待ちと、停止要求の取りこぼしを見つける。
    gate = Barrier(workers, timeout=15)

    def run(number):
        """制限時間ありと無限解析の中断を同じ負荷で試す。"""
        session = client.Session()
        session.setUp()
        samples = []
        try:
            session.send('setoption name UseBook value false')
            for i in range(rounds):
                opening = STARTS[(number+i) % len(STARTS)]
                pos = Position()
                for token in opening.split():
                    pos = pos.play(token)
                request = 'position startpos' + (' moves '+opening if opening else '')
                gate.wait()
                start = time.monotonic_ns()
                session.send(request, 'go movetime 140')
                answer = session.read('bestmove')[-1]
                duration = (time.monotonic_ns()-start)/1e6
                pos.play(answer.split()[1])
                session.send('go infinite')
                session.read('info depth 3')
                gate.wait()
                start = time.monotonic_ns()
                session.send('stop')
                answer = session.read('bestmove')[-1]
                delay = (time.monotonic_ns()-start)/1e6
                pos.play(answer.split()[1])
                samples.append((duration, delay))
        finally:
            session.tearDown()
        return samples

    with ThreadPoolExecutor(max_workers=workers) as pool:
        samples = [item for series in pool.map(run, range(workers)) for item in series]
    times, stops = zip(*samples)
    print('同時数', workers, '応答数', len(samples), '140ms戦の中央値と最大', median(times), max(times),
          'stopの中央値と最大', median(stops), max(stops), '超過', sum(t >= 140 for t in times))
    assert max(times) < 140 and max(stops) < 140


if __name__ == '__main__':
    measure(7, 64)
