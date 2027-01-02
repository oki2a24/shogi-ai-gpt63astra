"""活動枠の終了判定をコマンド境界で検証する。"""
import sys
import unittest
from unittest.mock import patch
import cycle


class FinishTest(unittest.TestCase):
    """実験の終了と活動枠の終了を区別する。"""

    def test_previous_stop(self):
        """第11回の活動14分、待機802秒では終了できない。"""
        # why: 不採用や開始集合の補充後に6分残して止めない。
        self.assertEqual(cycle.finish(100, 1742, [(100,902)], '次案', None), 3)

    def test_boundary(self):
        """残り3分ちょうどで新たな投入を止める。"""
        # why: 重複した待機の二重控除や境界のずれを検出する。
        for now, expected in [(1229,3),(1230,0)]:
            self.assertEqual(cycle.finish(100, now, [(150,210),(110,180),(180,190),(220,230)], '次案', None), expected)

    def test_invalid(self):
        """未確定の待機や理由のない早期終了を拒む。"""
        # why: 記録漏れを終了許可として扱わない。
        for waits, reason in [([(100,201)],None), ([(150,120)],None), ([], ' ')]:
            with self.assertRaises(ValueError):
                cycle.finish(100,200,waits,'次案',reason)
        self.assertEqual(cycle.finish(100,200,[],'再開先','利用者指定の総局数に到達'),0)

    def test_command(self):
        """作業リストが空でも次の検討を指示する。"""
        # why: 記入し忘れや個別の上限到達で正常終了させない。
        with patch.object(sys, 'argv', ['cycle.py','finish','100']), patch('time.time', return_value=200):
            with self.assertRaises(SystemExit) as result:
                cycle.main()
            self.assertEqual(result.exception.code,3)
