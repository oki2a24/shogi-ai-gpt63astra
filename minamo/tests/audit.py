"""保存した対局を全手再生し、先後別の勝敗と実測応答時間を集計する。"""
import argparse
from collections import Counter
import json
import math
from pathlib import Path

from match import STARTS, play_game


def replay(game, cap):
    """記録済みの応答だけを対局審判に渡し、勝者、終了理由、全着手を照合する。"""
    moves = iter(game['moves'])

    def answer(_):
        reply = next(moves, None)
        if reply is None:
            raise TimeoutError()
        text, elapsed, depth = reply
        if not math.isfinite(elapsed) or elapsed < 0 or depth < 0:
            raise ValueError('異常な時間または深さ')
        return text, elapsed, depth

    actual = play_game((answer, answer), game['opening'], game['ms'], cap)
    for key in ('winner', 'reason', 'moves'):
        if actual[key] != game[key]:
            raise ValueError(f"開始番号 {game['index']} 手番 {game['candidate']} の {key} が不一致")


def summarize(games, cap=256):
    """一条件の先後入れ替え対局を検算する。未決着と引き分けは終了理由で区別できる。"""
    if not games:
        raise ValueError('記録なし')
    settings = {key: games[0][key] for key in ('ms', 'overhead', 'book')}
    colors = [[0, 0, 0], [0, 0, 0]]
    pairs = Counter()
    reasons = Counter()
    times = [[], []]
    for game in games:
        index, side = game['index'], game['candidate']
        if side not in (0, 1) or not 0 <= index < len(STARTS) or STARTS[index] != game['opening']:
            raise ValueError('開始局面または手番が不一致')
        if any(game[k] != v for k, v in settings.items()):
            raise ValueError('異なる設定が混在')
        replay(game, cap)
        pairs[index, side] += 1
        result = 2 if game['winner'] is None else int(game['winner'] != side)
        colors[side][result] += 1
        reasons[game['reason']] += 1
        start = len(game['opening'].split())
        for i, (_, elapsed, _) in enumerate(game['moves']):
            times[(start+i+side) % 2].append(elapsed)

    if any(pairs[i, 0] != pairs[i, 1] for i, _ in pairs):
        raise ValueError('同じ開始局面での先後の数が不一致')
    return {**settings, 'games': len(games), 'starts': len({i for i, _ in pairs}),
            'by_side': colors, 'total': list(map(sum, zip(*colors))), 'reasons': dict(reasons),
            'responses': list(map(len, times)), 'max_ms': [max(t, default=0) for t in times]}


def main():
    """ファイルごとに機械可読の検証結果を表示する。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('records', type=Path, nargs='+')
    parser.add_argument('--cap', type=int, default=256)
    args = parser.parse_args()
    for path in args.records:
        games = [json.loads(line) for line in path.read_text().splitlines()]
        print(path, json.dumps(summarize(games, args.cap), ensure_ascii=False))


if __name__ == '__main__':
    main()
