"""先後ペアと打ち切り条件を架空の対局結果で検査する。"""
import unittest

from score import assess


def _data(count):
    """各戦型の全開始で候補が先手勝ち、後手負けの試験入力を作る。"""
    groups = [list(range(i, count, 8)) for i in range(8)]
    games = [dict(index=i, candidate=c, winner=0, reason='resign')
             for i in range(count) for c in (0, 1)]
    return groups, games


class ScoreTest(unittest.TestCase):
    """戦型ごとに先後を組にした判定の境界を確かめる。"""

    def test_thresholds(self):
        """開発は五分で終了し、対凪・響は五分を許す。"""
        # why: どちらも五分で合格にすると開発不通過の案が本対局に進む。
        groups, games = _data(32)
        self.assertFalse(assess('development', groups, games)['passed'])
        games[1].update(winner=None, reason='draw')
        self.assertTrue(assess('development', groups, games)['passed'])
        self.assertTrue(assess('other', *_data(64))['passed'])

    def test_pairs_and_strata(self):
        """戦型内で成績が一定なら復元抽出しても区間は広がらない。"""
        # why: 先後を独立扱いしたり戦型を混ぜたりすると区間が変わる。
        groups, games = _data(192)
        for game in games:
            if game['index'] in groups[0]:
                game['winner'] = game['candidate']
        result = assess('main', groups, reversed(games))
        self.assertEqual(result['interval'], (0.5625, 0.5625))
        self.assertTrue(result['passed'])

    def test_uncertain(self):
        """得点率を満たしても開始間の分散が大きければ通さない。"""
        # why: 106開始で連勝、86開始で連敗なら五分を区間から排除できない。
        groups, games = _data(192)
        for g in games:
            g['winner'] = g['candidate'] if g['index'] < 106 else 1-g['candidate']
        result = assess('main', groups, games)
        self.assertGreater(result['rate'], .55)
        self.assertLessEqual(result['interval'][0], .5)
        self.assertFalse(result['passed'])

    def test_main_rate(self):
        """信頼区間が五分を超えても得点率55%未満なら通さない。"""
        # why: 戦型内のばらつきが小さくても改善の幅を別に求める。
        groups, games = _data(192)
        for g in games:
            if g['index'] in groups[0] and g['candidate'] == 1:
                g.update(winner=None, reason='draw')
        result = assess('main', groups, games)
        self.assertEqual(result['interval'], (.53125, .53125))
        self.assertFalse(result['passed'])

    def test_invalid_index(self):
        """予定表に整数以外の開始番号を許さない。"""
        # why: 真偽値や浮動小数は整数と同じキーとして通ってしまう。
        groups, games = _data(32)
        groups[0][0] = False
        self.assertRaises(ValueError, assess, 'development', groups, games)

    def test_limit(self):
        """未決着の半点と全敗扱いを両方報告する。"""
        # why: 1局の打ち切りだけで開発の可否が変わる例を見落とさない。
        groups, games = _data(32)
        games[1].update(winner=None, reason='limit')
        result = assess('development', groups, games)
        self.assertEqual(result['rate'], 32.5/64)
        self.assertTrue(result['passed'])
        self.assertFalse(result['limits_as_losses']['passed'])

    def test_faults(self):
        """候補の時間超過と反則は得点率にかかわらず失格にする。"""
        # why: 連続王手による負けも通常の敗戦とは区別する必要がある。
        groups, games = _data(32)
        games[1]['winner'] = 1
        for reason in ('time', 'timeout', 'illegal', 'perpetual'):
            games[3]['reason'] = reason
            self.assertFalse(assess('development', groups, games)['passed'])
            games[3].update(reason='resign')

    def test_invalid(self):
        """局数不足、配分違い、先後の重複、不整合な結果を拒否する。"""
        # why: 未完の対局を少ない母数で確定できると期限の意味がなくなる。
        groups, games = _data(32)
        for bad in (games[:-1], games[:-1]+[games[0]], games+[games[0]],
                    games[:-1]+[dict(games[-1], reason='draw')]):
            self.assertRaises(ValueError, assess, 'development', groups, bad)
        self.assertRaises(ValueError, assess, 'main', groups, games)
        self.assertRaises(ValueError, assess, 'development', groups[::-1][:7]+[groups[1]], games)
