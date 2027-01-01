"""候補順の追加が探索のほかの条件に混ざらないことを確認する。"""
import json
from pathlib import Path
import subprocess
import tempfile
import unittest

import holdout
import experiment
import probe
import sample


class Experiment(unittest.TestCase):
    """別ビルドで候補の順序、原点、無効時の互換性を検査する。"""

    @classmethod
    def setUpClass(cls):
        """テスト専用の試作機を空の作業先に作る。"""
        cls.tmp = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.tmp.cleanup)
        cls.root = Path(cls.tmp.name)
        subprocess.run(['sh', holdout.HERE / 'build.sh', cls.root], check=True)

    def _measure(self, name, history):
        return json.loads(subprocess.check_output([self.root / name], input=history+'\n', text=True))

    def test_off(self):
        """変更無効で提出版と同じ探索を再現する。"""
        # why: 計測用の分岐や置換表を変更した影響を加点の効果と取り違えない。
        history = '7g7f 3c3d 8h2b+ 8b2b'
        with probe.engine() as engine:
            actual = probe.search(engine, history, 160000)
        self.assertEqual(self._measure('off', history)['result'], actual)

    def test_moves(self):
        """置換表のない最初の反復で、順序だけを変え全合法手を読む。"""
        # why: 手の消失・重複・短縮用の元の点数への加算を検出する。
        history = '7g7f 3c3d 8h2b+ 8b2b'
        pos, _ = sample.replay(history.split())
        before, after = [self._measure(name, history) for name in ('off', 'on')]
        self.assertEqual(before['original'], after['original'])
        self.assertNotEqual(before['moves'], after['moves'])
        for report in (before, after):
            self.assertCountEqual(report['moves'], [m for m, _ in pos.options()])
            self.assertGreaterEqual(report['rechecks'], 0)

    def test_comparison(self):
        """候補順位は1始まりで、無効時の不一致や順序の改ざんを拒む。"""
        # why: 目的の手を読めていない検査や条件違いの探索で改善を判定しない。
        off, on = [self._measure(name, '') for name in ('off', 'on')]
        row = {'160000': off['result'], '640000': dict(move=off['moves'][0]), 'history': ''}
        report = experiment.compare(row, off, on)
        self.assertEqual(report['off']['rank'], 1)
        with self.assertRaises(ValueError):
            experiment.compare(row, dict(off, result={}), on)
        with self.assertRaises(ValueError):
            experiment.compare(row, off, dict(on, moves=on['moves'][::-1]))

    def test_limits(self):
        """根と直下だけに加点し、置換表の手と静止探索の点数を維持する。"""
        # why: 深い節点まで計算を増やさず、既に分かった有力手を後回しにしない。
        subprocess.run([self.root / 'check'], check=True)


if __name__ == '__main__':
    unittest.main()
