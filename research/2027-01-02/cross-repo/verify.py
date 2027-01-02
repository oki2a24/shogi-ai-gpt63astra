"""保存した対局を全手照合し、先後ペア単位で得点率を集計する。"""
from collections import Counter, defaultdict
from pathlib import Path
from statistics import median
import json
import math
import sys

from compare import audit, cap, limit, mode, rows

sys.path.insert(0, str(Path(__file__).resolve().parents[2]/'2026-12-31/matches'))
from score import _measure


def verify(path):
    """開始局面・先後・時計・全着手・終局と集計を照合する。"""
    games = list(map(json.loads, path.read_text().splitlines()))
    planned = {(r['index'], side): r for r in rows for side in (0, 1)}
    groups = defaultdict(list)
    for row in rows:
        groups[row['family']].append(row['index'])

    outcomes = Counter()
    reasons = Counter()
    responses = [[], []]
    for game in games:
        index, side = game['index'], game['candidate']
        row = planned.pop((index, side))
        assert (game['opening'], game['family'], game['ms']) == (row['opening'], row['family'], limit)
        if mode == 'nodes':
            assert not any(game[k]['node_limit_exceeded'] for k in ('saku_stats', 'muse_stats'))
        audit.replay(game, cap)
        winner = game['winner']
        outcome = '朔' if winner == side else 'Muse' if winner is not None else '引分・未決着'
        outcomes[outcome, side] += 1
        reasons[outcome, game['reason']] += 1
        turn = len(row['opening'].split()) % 2
        for ply, (_, elapsed, _) in enumerate(game['moves']):
            responses[(turn + ply) % 2 != side].append(elapsed)
    assert not planned

    result = _measure('comparison', groups.values(), games, 0, .5)
    rate = result['rate']
    elo = 400 * math.log10(rate / (1 - rate)) if 0 < rate < 1 else None
    print('局数', len(games), '時間ms' if mode == 'clock' else '応答上限ms', limit)
    print('朔の手番別', sorted(outcomes.items()))
    print('終局理由', sorted(reasons.items()))
    print('得点率、95%区間、Elo換算', rate, result['interval'], elo)
    print('応答時間の中央値と最大（朔、Muse）', [(median(r), max(r)) for r in responses])


if __name__ == '__main__':
    verify(Path(__file__).with_name(f'{mode}.jsonl'))
