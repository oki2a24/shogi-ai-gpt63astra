"""同時実行下で標準入出力の往復を外部時計で計測する。"""
from concurrent.futures import ThreadPoolExecutor
import subprocess
import time
import statistics

def trial(index):
    """手番ごとの持ち時間を変え、停止を含む四条件を順に測る。"""
    with subprocess.Popen(['./Kasumi'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True) as p:
        def send(line):
            """コマンドを即時送信する。"""
            print(line,file=p.stdin,flush=True)
        def wait(keyword):
            """指定の応答を受け取るまで読み進める。"""
            for line in p.stdout:
                if line.startswith(keyword):
                    return line
            raise RuntimeError(keyword)
        results=[]
        try:
            send('usi')
            wait('usiok')
            send('setoption name UseBook value false\nsetoption name MoveOverhead value 60\nisready')
            wait('readyok')
            for n in range(8):
                for cmd,bound in [('btime 9000 wtime 0 byoyomi 145',145),
                                  ('btime 0 wtime 260 winc 130',260),
                                  ('btime 100 wtime 4200',4200),('infinite',150)]:
                    send('position startpos moves 7g7f')
                    begin=time.monotonic_ns()
                    send('go '+cmd)
                    if cmd=='infinite':
                        time.sleep(.04)
                        begin=time.monotonic_ns()
                        send('stop')
                    line=wait('bestmove')
                    ms=(time.monotonic_ns()-begin)/1e6
                    assert ms<bound and 'resign' not in line,(cmd,ms,line)
                    results.append(ms)
        finally:
            send('quit')
        return results

with ThreadPoolExecutor(8) as pool:
    rows=list(pool.map(trial,range(8)))
for i,tag in enumerate(['byoyomi','increment','sudden','stop']):
    values=[v for row in rows for v in row[i::4]]
    print(tag,len(values),statistics.median(values),max(values))
