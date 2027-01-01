"""学習開始時点の係数と更新の再現性の試験。"""
from pathlib import Path
import subprocess
import tempfile
import unittest
import os
from unittest.mock import patch

import dataset
import sample
import probe


class Fit(unittest.TestCase):
    """小さな人工データで学習器の開始条件と出力を確認する。"""

    def test_candidate(self):
        """試作名、採用係数と着手の合法性を確認する。"""
        # why: 測定用の深い教師版を正式版や浅い版と取り違えない。
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp) / 'trial'
            subprocess.run(['sh', dataset.HERE / 'candidate.sh', root], check=True)
            self.assertEqual((root / 'patterns.inc').read_bytes(),
                             (dataset.HERE / 'deep.inc').read_bytes())
            dialog = probe.usi.Session()
            with patch.dict(os.environ, ENGINE=str(root / 'Saku-B')):
                dialog.setUp()
            try:
                self.assertIn('id name Saku experiment B', dialog.ident)
                self.assertTrue(probe.search(dialog, '7g7f', 160000)['pv'])
            finally:
                dialog.tearDown()

    def test_start(self):
        """初回の更新前の損失は朔1.0の整数係数での損失と一致する。"""
        # why: 既存の係数を消して学習すると教師の違いよりも初期化の影響が大きい。
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)
            subprocess.run(['sh', dataset.HERE / 'build.sh', path], check=True)
            inputs = '1 1 7g7f/900\n10 -1 7g7f/80 3c3d/-200\n'
            def run(*args):
                return subprocess.run([path / 'fit', *args], input=inputs, text=True,
                                      capture_output=True, check=True)
            ref = run('0', '0', '0', sample.SAKU / 'src/patterns.inc')
            trained = run('4', '.79', '0', '.40')
            initial = trained.stderr.splitlines()[1].split()[1:]
            self.assertEqual(initial, ref.stderr.splitlines()[-1].split()[1:])
            self.assertNotEqual(initial, ref.stderr.splitlines()[1].split()[1:])
            self.assertEqual(trained.stdout, run('4', '.79', '0', '.40').stdout)
            self.assertEqual(trained.stdout.count(','), 18800)
            self.assertEqual(len(trained.stderr.splitlines()), 7)


if __name__ == '__main__':
    unittest.main()
