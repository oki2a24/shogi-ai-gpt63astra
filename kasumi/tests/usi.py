"""実プロセスと行単位で通信して探索寿命を検査する。"""
import subprocess
import queue
import threading
import time

p = subprocess.Popen(['./Kasumi'], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
lines = queue.Queue()

def read():
    """探索情報を読み飛ばす。"""
    for line in p.stdout:
        if not line.startswith(('info ', 'id ', 'option ')):
            lines.put(line.strip())

threading.Thread(target=read, daemon=True).start()

def ask(cmd, prefix):
    """応答の先頭語を照合する。"""
    print(cmd, file=p.stdin, flush=True)
    s = lines.get(timeout=4)
    assert s.startswith(prefix), (cmd, s)
    return s

try:
    # why: 直後の停止や別局面への移行で古い応答を混入させない。
    ask('usi','usiok')
    ask('isready','readyok')
    ask('position startpos\ngo depth 2 searchmoves 2g2f','bestmove 2g2f')
    for mode,end in [('infinite','stop'), ('ponder byoyomi 100','ponderhit')]:
        print('go '+mode,file=p.stdin,flush=True)
        time.sleep(.08)
        assert lines.empty()
        ask(end,'bestmove ')
    # why: 王手応手なしの局面と一手詰めを区別する。
    ask('position sfen 3lkl3/9/4G4/9/9/9/9/9/K8 b G 1\ngo mate 500','checkmate G*5b')
    ask('position sfen 3lkl3/4G4/4G4/9/9/9/9/9/K8 w - 2\ngo depth 1','bestmove resign')
finally:
    print('quit',file=p.stdin,flush=True)
    assert p.wait(timeout=2)==0
