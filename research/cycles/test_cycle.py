"""活動時間と予備対局の判定を検査する。"""
import unittest
import cycle


class CycleTest(unittest.TestCase):
    """計算待ちの扱いと採否の境界を固定する。"""

    def test_budget(self):
        """待機だけを除いた残り秒を返す。"""
        # why: 計算と並行して考えた時間は活動に含める。
        self.assertEqual(cycle.remaining(100, 1300, 300), 300)
        self.assertEqual(cycle.remaining(100, 1400, 0), 0)
        with self.assertRaises(ValueError):
            cycle.remaining(100, 110, 20)

    def test_result(self):
        """未完・五分・反則で進めない。"""
        # why: 局数不足や時間切れを勝ち越しで隠さない。
        games = [dict(candidate=0, winner=i%2, reason='no_moves') for i in range(16)]
        self.assertEqual(cycle.verdict(games[:-1]), '未完')
        self.assertEqual(cycle.verdict(games), '打ち切り')
        games[1]['winner'] = 0
        self.assertEqual(cycle.verdict(games), '開発対局へ')
        games[3]['reason'] = 'time'
        self.assertEqual(cycle.verdict(games), '打ち切り')

    def test_resume(self):
        """片側だけ保存した後の再開と設定変更を検査する。"""
        # why: 中断前の敗戦をやり直したり別候補の結果を混ぜたりしない。
        from tempfile import TemporaryDirectory
        from unittest.mock import patch
        import json

        records = cycle.ROOT/'research/2027-01-02/saku-history/pilot.jsonl'
        binaries = [cycle.STARTS, records]
        plan = cycle.schedule(242, binaries)
        games = {(g['index'], g['candidate']): g
                 for g in map(json.loads, records.read_text().splitlines())}
        with TemporaryDirectory() as folder:
            path = cycle.Path(folder)/'games'
            first = (242, 0)
            path.write_text(json.dumps({**plan[first], **games[first]})+'\n')

            def replay(meta, binaries):
                key = meta['index'], meta['candidate']
                self.assertNotEqual(key, first)
                return {**meta, **games[key]}

            with patch.object(cycle, 'play', side_effect=replay) as play:
                cycle.run(path, plan, binaries, True)
                self.assertEqual(play.call_count, 15)
                cycle.run(path, plan, binaries, True)
                self.assertEqual(play.call_count, 15)
            with self.assertRaises(ValueError):
                cycle.run(path, cycle.schedule(242, binaries[::-1]), binaries[::-1], False)
