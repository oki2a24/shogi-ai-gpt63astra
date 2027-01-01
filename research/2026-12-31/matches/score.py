"""独立審判で照合済みの1条件分を、固定した開始の先後ペアで判定する。"""
from collections import Counter
import random
from statistics import quantiles

_STARTS = {'development': 32, 'main': 192, 'other': 64}
_FAULTS = {'time', 'timeout', 'illegal', 'perpetual'}
_DECISIVE = _FAULTS | {'no_moves', 'resign', 'declaration'}


def _check(stage, groups, games):
    """8戦型の開始番号と、各開始に対する候補の両手番を照合する。"""
    count = _STARTS.get(stage)
    if not count or len(groups) != 8 or any(len(g) != count//8 for g in groups):
        raise ValueError('段階または戦型別の開始数が不正')
    if any(type(i) is not int or i < 0 for group in groups for i in group):
        raise ValueError('開始番号は非負整数に限る')
    pending = {(index, side) for group in groups for index in group for side in (0, 1)}
    if len(pending) != 2*count:
        raise ValueError('開始番号が重複')
    for game in games:
        key = game['index'], game['candidate']
        if any(type(v) is not int for v in key) or key not in pending:
            raise ValueError(f'予定外または重複した対局 {key}')
        pending.remove(key)
        reason, winner = game['reason'], game['winner']
        if winner is None:
            if reason not in ('draw', 'limit'):
                raise ValueError(f'勝者が欠落 {key}')
        elif type(winner) is not int or winner not in (0, 1) or reason not in _DECISIVE:
            raise ValueError(f'勝敗と終局理由が不整合 {key}')
    if pending:
        raise ValueError(f'未完了 {len(pending)}局')


def _measure(stage, groups, games, faults, limit_score):
    """各開始の2局をまとめて戦型内で同数だけ復元抽出する。"""
    scores = Counter()
    for g in games:
        if g['reason'] == 'limit':
            points = limit_score
        elif g['reason'] == 'draw':
            points = .5
        else:
            points = int(g['candidate'] == g['winner'])
        scores[g['index']] += points
    strata = [[scores[i] for i in group] for group in groups]
    rate = sum(scores.values()) / len(games)
    rng = random.Random(20261231)
    samples = [sum(sum(rng.choices(group, k=len(group))) for group in strata) / len(games)
               for _ in range(10000)]
    cuts = quantiles(samples, n=40, method='inclusive')
    low, high = cuts[0], cuts[-1]
    if stage == 'main':
        enough = rate >= .55 and low > .5
    elif stage == 'development':
        enough = rate > .5
    else:
        enough = rate >= .5
    return dict(rate=rate, interval=(low, high), passed=enough and faults == 0)


def assess(stage, groups, games):
    """判定段階、順序固定の8戦型別開始番号列、1条件の全棋譜から成績を返す。"""
    games = list(games)
    _check(stage, groups, games)
    faults = sum(g['reason'] in _FAULTS and g['winner'] != g['candidate'] for g in games)
    limits = sum(g['reason'] == 'limit' for g in games)
    main = _measure(stage, groups, games, faults, .5)
    strict = _measure(stage, groups, games, faults, 0) if limits else main.copy()
    return dict(**main, faults=faults, limits=limits, limits_as_losses=strict)
