"""対局条件、反則、再開の契約を実戦前に検査する。"""
import json
from pathlib import Path
import tempfile
import time
import unittest
from unittest.mock import patch

import development as dev


class DevelopmentTest(unittest.TestCase):
    """一部だけ終わった対局と本判定の混入を区別する。"""

    def setUp(self):
        """試験ごとに空の保存先と開発用の最初の開始を用意する。"""
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.folder = Path(self.tmp.name)
        self.rows = dev.plan('dev1')
        self.first = self.rows[0]

    def test_plan(self):
        """開発対局の番号は確定した2組だけに制限する。"""
        # why: 本判定の局面が1つでも試されると選別から独立しなくなる。
        self.assertEqual([r['index'] for r in self.rows], list(range(162, 194)))
        self.assertEqual([r['index'] for r in dev.plan('dev2')], list(range(194, 226)))
        self.assertRaises(ValueError, dev.plan, 'main')

    def test_usi(self):
        """模擬エンジンで時計と節点の送信内容、定跡・予測読みの無効化を確認する。"""
        # why: 節点と実時計が同時に効くと固定節点での比較が壊れる。
        binary = self.folder / 'fake'
        log = self.folder / 'sent'
        binary.write_text("""#!/usr/bin/env python3
import sys
with open(__file__[:-4]+'sent', 'w') as f:
    for line in sys.stdin:
        print(line.strip(), file=f)
        if line.strip() == 'usi': print('id name Saku experiment B\\nusiok',flush=True)
        if line.strip() == 'isready': print('readyok',flush=True)
        if line.startswith('go '): print('info depth 5 nodes 120 time 1\\nbestmove 7g7f',flush=True)
        if line.strip() == 'quit': break
""")
        binary.chmod(0o700)
        for mode, command in [('clock', 'go movetime 240'), ('nodes', 'go nodes 160000')]:
            with dev.player(binary, 'Saku experiment B', mode) as choose:
                move, elapsed, depth = choose('position startpos')
            self.assertEqual((move, depth), ('7g7f', 5))
            lines = log.read_text().splitlines()
            self.assertEqual([s for s in lines if s.startswith('go ')], [command])
            for option in ('UseBook value false', 'USI_Ponder value false', 'USI_Hash value 64',
                           'MoveOverhead value 120'):
                self.assertIn('setoption name ' + option, lines)

    def test_replay(self):
        """終局と制限時間の整合性を確認し、異なる条件の記録を拒否する。"""
        # why: 時間切れを通常負けとして保存すると反則ゼロの条件をすり抜ける。
        game = dict(dev.metadata(self.first, 0, 'clock'), moves=[['7g7f', 240, 1]],
                    reason='time', winner=1)
        dev.verify(game, self.first, 0, 'clock')
        for change in [dict(winner=0), dict(reason='resign'), dict(ms=241), dict(opening=''),
                       dict(candidate=1), dict(weights='invalid'), dict(jobs=5)]:
            self.assertRaises(ValueError, dev.verify, dict(game, **change), self.first, 0, 'clock')
        self.assertRaises(ValueError, dev.verify, game, self.first, 0, 'nodes')

    def test_resume(self):
        """先手側だけ保存済みなら欠けた後手だけを実行し、2回目は何もしない。"""
        # why: 途中で時間切れを記録した局を上書きしてはいけない。
        row = self.first
        path = self.folder / 'clock.jsonl'
        saved = dict(dev.metadata(row, 0, 'clock'), moves=[], reason='timeout', winner=1)
        path.write_text(json.dumps(saved)+'\n')
        reply = dict(dev.metadata(row, 1, 'clock'), moves=[['resign', 10, 1]],
                     reason='resign', winner=1)
        with patch.object(dev, 'play', return_value=reply) as play:
            for _ in range(2):
                games = dev.run(path, [row], 'clock', None, time.time()+120)
            self.assertEqual(play.call_count, 1)
        self.assertEqual(games, [saved, reply])
        path.write_text(path.read_text()+json.dumps(reply)+'\n')
        self.assertRaises(ValueError, dev.load, path, [row], 'clock')

    def test_cutoff(self):
        """投入締切が近ければ未完を残し、2組目も先行させない。"""
        # why: 残りの検証時間を対局に使ったり、無条件で再検査したりしない。
        with patch.object(dev, 'play', side_effect=AssertionError('投入禁止')):
            self.assertEqual(dev.run(self.folder/'a', self.rows, 'clock', None, time.time()+5), [])
        self.assertRaises(ValueError, dev.require_pass, self.folder)

    def test_mismatched_binary(self):
        """ファイル名だけが同じ別バージョンでの再開を拒否する。"""
        # why: 係数または実行ファイルが異なる対局を合算しない。
        (self.folder/'Saku-B').write_bytes(b'wrong')
        self.assertRaises(ValueError, dev.check_files, self.folder/'Saku-B')

    def test_gate(self):
        """時計で勝ち越し、節点で負け越す例と反則がある例を区別する。"""
        # why: 固定節点の得点率による事後選別と、反則の見落としを両方防ぐ。
        for mode in ('clock', 'nodes'):
            records = []
            for r in self.rows:
                for side in (0, 1):
                    moves = [['resign', 1, 0]]
                    if (mode == 'clock') != bool(side):
                        moves.insert(0, ['1i1h', 1, 1])
                    game = dict(dev.metadata(r, side, mode), moves=moves, reason='resign',
                                winner=1 if len(moves) == 1 else 0)
                    records.append(game)
            path = self.folder/f'dev1-{mode}.jsonl'
            path.write_text(''.join(json.dumps(r)+'\n' for r in records))
        dev.require_pass(self.folder)
        records[0].update(moves=[], reason='timeout', winner=1)
        path.write_text(''.join(json.dumps(r)+'\n' for r in records))
        self.assertRaises(ValueError, dev.require_pass, self.folder)


class NodeOrderTest(unittest.TestCase):
    """エンジンごとに異なるUSI報告の語順を検査する。"""

    def test_time_before_nodes(self):
        """時間が節点数より先でも上限超過を検出する。"""
        # why: 響と凪の報告では5番目が経過時間で、節点数はその後に現れる。
        with tempfile.TemporaryDirectory() as folder:
            binary = Path(folder)/'fake'
            binary.write_text("""#!/usr/bin/env python3
import sys
for line in sys.stdin:
    if line.strip() == 'usi': print('id name Trial', 'usiok', sep=chr(10), flush=True)
    if line.strip() == 'isready': print('readyok', flush=True)
    if line.startswith('go '):
        print('info depth 3 time 1 nodes 160001', 'bestmove 7g7f', sep=chr(10), flush=True)
    if line.strip() == 'quit': break
""")
            binary.chmod(0o700)
            with dev.player(binary, 'Trial', 'nodes') as choose:
                self.assertRaisesRegex(ValueError, '節点上限超過', choose, 'position startpos')
