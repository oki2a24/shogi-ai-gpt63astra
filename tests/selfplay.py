"""Kohakuの2プロセスを対局させ、応答時間と合法性を毎手検証する。"""
import argparse
from contextlib import contextmanager
from pathlib import Path
import queue
import statistics
import subprocess
import threading
import time


@contextmanager
def session(*args):
    """プロセスを起動し、タイムアウト付きの行単位の送受信を提供する。"""
    with subprocess.Popen(args, stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True) as proc:
        lines = queue.Queue()

        def read_output():
            """応答が途切れたときにも呼び出し側の制限時間を機能させる。"""
            for line in proc.stdout:
                lines.put(line.rstrip())
            lines.put(None)

        def send(command, prefix=None, timeout=3):
            """コマンドを送信し、指定した応答までの行を返す。"""
            deadline = time.monotonic() + timeout
            proc.stdin.write(command + "\n")
            proc.stdin.flush()
            result = []
            while prefix is not None:
                try:
                    line = lines.get(timeout=max(0, deadline - time.monotonic()))
                except queue.Empty:
                    raise TimeoutError(f"{args[0]} が {command} に応答しません") from None
                if line is None:
                    raise RuntimeError(f"{args[0]} が {command} の処理中に終了しました")
                if line.startswith("info string invalid"):
                    raise ValueError(line)
                result.append(line)
                if line.startswith(prefix):
                    break
            return result

        threading.Thread(target=read_output, daemon=True).start()
        try:
            yield send
            proc.stdin.close()
            if proc.wait(timeout=3) != 0:
                raise RuntimeError(f"{args[0]} が異常終了しました")
        finally:
            if proc.poll() is None:
                proc.kill()


def search_data(lines):
    """定跡手と、最後に報告された探索の深さ・ノード数・NPSを区別する。"""
    for line in reversed(lines):
        if line.startswith("info string book "):
            return "定跡", "-", "-"
        if line.startswith("info depth "):
            fields = line.split()
            return tuple(fields[fields.index(key) + 1] for key in ("depth", "nodes", "nps"))
    return "-", "-", "-"


def test_selfplay(engine, rules, plies, movetime, no_book):
    """平手から対局し、毎手の時間と合法性を対局用エンジンの外から検証する。"""
    # why: 棋譜が長くなっても制限時間内に合法手を返し、誤った投了や勝ち宣言をしない。
    history, times = [], []
    over = []
    reason = "指定手数"
    with session(engine) as black, session(engine) as white, session(rules, "--replay") as verify:
        for player in (black, white):
            player("usi", "usiok")
            if no_book:
                player("setoption name UseBook value false")
            player("isready", "readyok")
            player("usinewgame")

        print("手数 手番 指し手 応答ms 深さ nodes nps")
        for ply in range(1, plies + 1):
            player = black if ply % 2 else white
            side = "先" if ply % 2 else "後"
            player("position startpos" + (" moves " + " ".join(history) if history else ""))
            start = time.monotonic_ns()
            reply = player(f"go movetime {movetime}", "bestmove ", movetime / 1000 + 2)
            elapsed = (time.monotonic_ns() - start) / 1_000_000
            times.append(elapsed)
            if elapsed >= movetime:
                over.append(ply)
            move = reply[-1].split()[1]
            print(ply, side, move, f"{elapsed:.2f}", *search_data(reply), flush=True)
            status = verify(move, "")[0]
            if status != "ok":
                reason = {"win": "入玉宣言", "resign": "合法手なし",
                          "repetition": "同一局面4回（勝敗判定なし）"}[status]
                break
            history.append(move)
        black("quit")
        white("quit")

    print(f"{reason}で終了。{len(times)}応答を照合。制限 {movetime} ms、"
          f"中央値 {statistics.median(times):.2f} ms、最大 {max(times):.2f} ms、"
          f"時間超過 {len(over)} 件")
    if over:
        raise AssertionError(f"時間超過の手数 {over}")


if __name__ == "__main__":
    root = Path(__file__).resolve().parents[1]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("engine", type=Path, nargs="?", default=root / "Kohaku")
    parser.add_argument("--rules", type=Path, default=root / "build" / "test-rules")
    parser.add_argument("--plies", type=int, default=60, help="対局の上限手数")
    parser.add_argument("--movetime", type=int, default=150, help="一手の制限時間（ミリ秒）")
    parser.add_argument("--no-book", action="store_true", help="定跡を利用しない")
    args = parser.parse_args()
    if min(args.plies, args.movetime) < 1:
        parser.error("手数と時間には正の整数を指定してください")
    test_selfplay(args.engine.resolve(), args.rules.resolve(), args.plies, args.movetime, args.no_book)
