"""GUIと同様に標準入出力だけでエンジンを検証する。"""
import os
import queue
import re
import subprocess
import sys
import threading
import time
from pathlib import Path

ENGINE = Path(sys.argv[1] if len(sys.argv) > 1 else "./Kohaku").resolve()
ONE = "3lkl3/3p1p3/4S4/9/9/9/9/9/K8 b G 1"
THREE = "3lkl3/3p1p3/4s4/4RN3/9/9/9/9/K8 b g 1"
MOVE = r"(?:[1-9][a-i][1-9][a-i]\+?|[PLNSGBR]\*[1-9][a-i])"
lines = queue.Queue()


def read_output():
    """時間切れを呼び出し側で検知するため、独立に出力を読み取る。"""
    for line in engine.stdout:
        lines.put(line.strip())
    lines.put(None)


def send(command):
    """GUIの改行を模して送信する。"""
    engine.stdin.write(command + "\r\n")
    engine.stdin.flush()


def until(prefix, timeout=3):
    """応答末尾までを返し、定めた時間内に応答がなければ失敗する。"""
    end = time.monotonic() + timeout
    result = []
    while True:
        try:
            line = lines.get(timeout=max(0, end - time.monotonic()))
        except queue.Empty:
            raise AssertionError((prefix, result, "応答時間切れ")) from None
        assert line is not None, (prefix, "予期しない終了")
        result.append(line)
        if line.startswith(prefix):
            return result


def bestmove(go, timeout=3):
    """正しい形式の対局応答を一つ取得する。"""
    send(go)
    result = until("bestmove ", timeout)
    assert re.fullmatch(rf"bestmove (?:{MOVE}|resign|win)(?: ponder {MOVE})?", result[-1]), result
    return result[-1].split()[1], result[:-1]


def test_handshake():
    """エンジン登録、オプション、初期化と新規対局を検証する。"""
    # why: GUIはエンジンを起動したまま複数局指す。
    send("usi")
    reply = until("usiok")
    assert any(line.startswith("id name ") for line in reply)
    assert any(line.startswith("option name USI_Hash ") for line in reply)
    send("setoption name USI_Hash value 8")
    send("setoption name Unknown value 123")
    send("isready")
    until("readyok")
    send("usinewgame")
    send("position startpos")
    assert bestmove("go btime 1000 wtime 1000 byoyomi 100")[0] == "7g7f"
    send("gameover draw")
    send("setoption name UseBook value false")
    send("isready")
    until("readyok")
    send("usinewgame")


def test_input():
    """SFEN、指し手制限、無効な棋譜を検証する。"""
    # why: 壊れた手順の途中で局面を確定すると、次の対局応答が反則手になる。
    send("position startpos moves 7g7f 3c3d")
    assert bestmove("go depth 1 searchmoves 8h2b+")[0] == "8h2b+"
    send("position startpos moves 7g7f 3c3d P*5e")
    until("info string")
    assert bestmove("go nodes 1 searchmoves 2g2f")[0] == "2g2f"
    send("position sfen " + ONE + " moves G*5b")
    assert bestmove("go depth 1")[0] == "resign"
    send("position sfen 4K4/PPPPPPPPP/4L4/9/9/9/9/9/k8 b 2RB3G 1")
    assert bestmove("go depth 1")[0] == "win"


def test_mate():
    """対局思考と詰将棋専用コマンドを検証する。"""
    # why: 途中までの王手列を詰みと誤って返さない。
    send("position sfen " + ONE)
    move, info = bestmove("go movetime 300")
    assert move == "G*5b" and any("score mate 1" in line for line in info)
    send("position sfen " + THREE)
    send("go mate 1000")
    proof = until("checkmate ")[-1].split()
    assert len(proof) == 4 and proof[2] == "G*5b", proof
    send("position startpos")
    send("go mate 1000")
    assert until("checkmate ")[-1] == "checkmate nomate"


def test_mate_repetition():
    """先行する詰み探索も対局の履歴を考慮する。"""
    # why: 4d5dで同一局面4回目になるため、その先の金打ちを詰みとしてはいけない。
    send("position sfen 3lk4/3p1p3/9/4R2N1/9/9/9/9/K8 w G 1 moves "
         "5a4a 5d4d 4a5a 4d5d 5a4a 5d4d 4a5a 4d5d 5a4a 5d4d 4a5a")
    move, info = bestmove("go movetime 200")
    assert not any("score mate " in line and " pv 4d5d" in line for line in info), (move, info)


def test_clocks():
    """固定・秒読み・加算・使い切りの時計で応答までの実時間を測る。"""
    # why: 後手で先手の時計が長い場合や持ち時間ゼロのときにも応答を保証する。
    send("position startpos moves 7g7f")
    for command, limit in [
        ("go movetime 250", 0.250),
        ("go btime 60000 wtime 0 byoyomi 250", 0.250),
        ("go btime 60000 wtime 250 binc 1000 winc 1000", 0.250),
        ("go btime 60000 wtime 0 byoyomi 0", 0.100),
        ("go byoyomi 0", 0.100),
        ("go btime 60000", 0.100),
    ]:
        start = time.monotonic()
        move, info = bestmove(command, timeout=limit + 0.1)
        elapsed = time.monotonic() - start
        print(f"{command} -> {move}, {elapsed * 1000:.1f} ms")
        assert elapsed < limit and re.fullmatch(MOVE, move)
        if limit > 0.1:
            assert any(" pv " in line and " nodes " in line for line in info)


def test_async():
    """無制限思考、先読み、即時停止を検証する。"""
    # why: GUIがstopを送れるよう思考中も入力を受け、応答は一度だけ出す。
    send("position startpos")
    send("go infinite")
    until("info depth")
    send("stop")
    assert re.fullmatch(MOVE, until("bestmove ", 1)[-1].split()[1])
    send("go ponder movetime 150")
    time.sleep(0.20)
    send("isready")
    assert not any(s.startswith("bestmove") for s in until("readyok"))
    send("ponderhit")
    until("bestmove ", 1)
    for _ in range(5):
        send("go infinite")
        send("stop")
        assert re.fullmatch(MOVE, until("bestmove ", 1)[-1].split()[1])
    send("isready")
    assert until("readyok") == ["readyok"]


if __name__ == "__main__":
    with subprocess.Popen([ENGINE], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True,
                          cwd=os.path.dirname(ENGINE.parent)) as engine:
        threading.Thread(target=read_output, daemon=True).start()
        try:
            test_handshake()
            test_input()
            test_mate()
            test_mate_repetition()
            test_clocks()
            test_async()
            send("quit")
            assert engine.wait(timeout=2) == 0
        finally:
            if engine.poll() is None:
                engine.kill()
    print("USI: OK")
