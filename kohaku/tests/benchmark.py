"""定跡と前の探索の影響を除き、GUIから見た応答と最終完了深さを測る。"""
import statistics
import sys
import time
from pathlib import Path
from selfplay import session, search_data

ROOT = Path(__file__).resolve().parents[1]
POSITIONS = {
    "平手": "",
    "横歩取り14手": "7g7f 3c3d 2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 2e2d 2c2d 2h2d 8e8f 8g8f 8b8f",
    "自己対局60手": (
        "7g7f 7a6b 7i6h 6a5b 3i4h 5a4b 2g2f 8c8d 5i5h 3c3d 8h2b+ 3a2b "
        "4i5i B*6e 6h7g 2b3c 5h6h 4c4d 3g3f 6e5d 2h3h 9c9d 5i5h 8a9c "
        "8g8f 8d8e B*7e 8e8f 7e8f 8b8f 7g8f B*6d R*8a 6d1i+ 8a9a+ 1i2i "
        "3h3g P*8h L*5f 5d7f 6h7g N*6d 5f5c+ 6b5c 7g8h L*8g 8h7h 8g8i+ "
        "P*7g 7f6e 6g6f N*4e 6f6e 4e3g+ 7h8i R*6f 8i7h 3g4h 5h4h S*8i"
    ),
}


def benchmark(engine):
    """各局面を3回測り、完了した反復のNPS・深さと、応答時間を表示する。"""
    with session(engine) as send:
        send("usi", "usiok")
        send("setoption name UseBook value false")
        send("setoption name USI_Hash value 64")
        send("setoption name MoveOverhead value 80")
        send("isready", "readyok")
        for name, moves in POSITIONS.items():
            times, depths, speeds = [], [], []
            for _ in range(3):
                send("usinewgame")
                send("position startpos" + (" moves " + moves if moves else ""))
                send("isready", "readyok")
                start = time.monotonic_ns()
                lines = send("go movetime 500", "bestmove ")
                ms = (time.monotonic_ns() - start) / 1e6
                depth, nodes, speed = map(int, search_data(lines))
                print(name, lines[-1], f"{ms:.2f}ms depth {depth} nodes {nodes} nps {speed}")
                times.append(ms)
                depths.append(depth)
                speeds.append(speed)
            print(name, f"中央値 depth {statistics.median(depths)} nps {statistics.median(speeds)}",
                  f"最長応答 {max(times):.2f}ms")
            assert max(times) < 500
        send("quit")


if __name__ == "__main__":
    benchmark(Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else ROOT / "Kohaku")
