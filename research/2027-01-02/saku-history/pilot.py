"""毎手の履歴消去を朔1.0との同時間予備対局で比較する。"""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import argparse
import json
import sys

root = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(root/'minamo/tests'))
import audit
import match

ms, overhead, cap = 240, 120, 256
rows = {r['index']: r['opening'] for r in map(json.loads, (
    root/'research/2026-12-31/matches/openings.jsonl').read_text().splitlines())
    if 242 <= r['index'] <= 249}
plan = [(index, side) for index in rows for side in (0, 1)]


def play(index, side, work):
    """同じ開始局面から候補の手番を指定して対局する。"""
    with match.engine(work/'history/saku/Saku', ms, False, overhead) as candidate, \
         match.engine(work/'base/saku/Saku', ms, False, overhead) as base:
        pair = (base, candidate) if side else (candidate, base)
        game = match.play_game(pair, rows[index], ms, cap)
    game.update(index=index, candidate=side, overhead=overhead, book=False)
    audit.replay(game, cap)
    return game


def verify(path):
    """全16局の先後・時計・終局を検査し、候補の得点を返す。"""
    games = list(map(json.loads, path.read_text().splitlines()))
    assert sorted((g['index'], g['candidate']) for g in games) == plan
    audit.STARTS = tuple(rows.get(i) for i in range(max(rows)+1))
    for game in games:
        assert (game['ms'], game['overhead'], game['book']) == (ms, overhead, False)
    return audit.summarize(games, cap)


def main():
    """作業先を指定した場合だけ対局を実行し、保存棋譜は別途再検査する。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('record', type=Path)
    parser.add_argument('--work', type=Path)
    args = parser.parse_args()
    if args.work:
        with args.record.open('x') as out, ThreadPoolExecutor(4) as pool:
            pending = [pool.submit(play, index, side, args.work.resolve()) for index, side in plan]
            for task in pending:
                print(json.dumps(task.result(), ensure_ascii=False, separators=(',', ':')),
                      file=out, flush=True)
    print(json.dumps(verify(args.record), ensure_ascii=False))


if __name__ == '__main__':
    main()
