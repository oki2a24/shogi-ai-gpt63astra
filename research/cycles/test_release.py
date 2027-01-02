"""世代交代と対局の通過条件を検査する。"""
import unittest
import release


class ReleaseTest(unittest.TestCase):
    """世代をまたいでも同じ判定を適用する。"""

    def test_versions(self):
        """登録履歴の末尾だけを次の基準にする。"""
        # why: 試作ディレクトリの存在や文字列順で基準が変わるのを防ぐ。
        self.assertEqual(release.versions(['1.0']), ('1.0', '1.1'))
        self.assertEqual(release.versions(['1.0', '1.1']), ('1.1', '1.2'))
        self.assertEqual(release.versions([f'1.{i}' for i in range(10)]), ('1.9', '1.10'))
        with self.assertRaises(ValueError):
            release.versions(['1.0', '1.2'])

    def test_gate(self):
        """対局不足、反則、得点と区間の境界を確認する。"""
        # why: 主判定の勝ち越しだけで登録してしまうのを防ぐ。
        groups = [list(range(i*24, (i+1)*24)) for i in range(8)]
        games = [dict(index=i, candidate=c, winner=c if i < 106 else 1-c,
                      reason='no_moves') for i in range(192) for c in (0, 1)]
        self.assertEqual(release.judge('main', groups, games[:-1]), '未完')
        for g in games:
            g['winner'] = g['candidate'] if g['index'] % 24 < 13 else 1-g['candidate']
        self.assertEqual(release.judge('main', groups, games), '打ち切り')
        for g in games:
            g['winner'] = g['candidate']
        self.assertEqual(release.judge('main', groups, games), '通過')
        games[0].update(reason='time', winner=1)
        self.assertEqual(release.judge('main', groups, games), '打ち切り')

    def test_switch_on_commit(self):
        """登録コミットが完了した時だけ基準を切り替える。"""
        # why: 登録作業中の候補と正式版を取り違えない。
        from pathlib import Path
        import subprocess
        import tempfile
        from unittest.mock import patch

        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            registry = root/release.REGISTRY
            registry.parent.mkdir(parents=True)

            def git(*args):
                subprocess.run(['git', '-c', 'user.name=Test', '-c', 'user.email=test@example.org',
                                '-c', 'commit.gpgsign=false', *args], cwd=root, check=True)

            git('init', '-q')
            with patch.object(release.cycle, 'ROOT', root):
                registry.write_text('1.0\n')
                git('add', release.REGISTRY)
                git('commit', '-qm', '初期版')
                registry.write_text('1.0\n1.1\n')
                git('add', release.REGISTRY)
                self.assertEqual(release.current(), ('1.0', '1.1'))
                git('commit', '-qm', '次版登録')
                self.assertEqual(release.current(), ('1.1', '1.2'))

    def test_development(self):
        """節点戦と時計戦の通過条件を区別する。"""
        # why: 固定節点の負け越しだけで候補を落とさない。
        groups = [list(range(i*4, (i+1)*4)) for i in range(8)]
        games = [dict(index=i, candidate=c, winner=1-c, reason='no_moves')
                 for i in range(32) for c in (0, 1)]
        self.assertEqual(release.judge('dev1-nodes', groups, games), '通過')
        self.assertEqual(release.judge('dev1-clock', groups, games), '打ち切り')
        games[0]['reason'] = 'illegal'
        self.assertEqual(release.judge('dev1-nodes', groups, games), '打ち切り')

    def test_hold_and_other(self):
        """本戦は区間下限も必要で、別相手には五分を許す。"""
        # why: 点推定だけでの採用と、相手別の基準の混同を防ぐ。
        groups = [list(range(i*24, (i+1)*24)) for i in range(8)]
        games = [dict(index=i, candidate=c, winner=c if (i%24 < 13 or i in (13, 37)) else 1-c,
                      reason='no_moves') for i in range(192) for c in (0, 1)]
        self.assertEqual(release.judge('main', groups, games), '保留')
        groups = [list(range(i*8, (i+1)*8)) for i in range(8)]
        games = [dict(index=i, candidate=c, winner=0, reason='no_moves')
                 for i in range(64) for c in (0, 1)]
        self.assertEqual(release.judge('nagi', groups, games), '通過')
        games[0]['winner'] = 1
        self.assertEqual(release.judge('hibiki', groups, games), '打ち切り')

    def test_independent_engine(self):
        """別系統が採用された後はその名前と実行パスで比較する。"""
        # why: 朔の連番を付けなくても新しい最強版を引き継げるようにする。
        name, path = release.baseline(['1.0', 'Example 2.0\texample/Example'])
        self.assertEqual(name, 'Example 2.0')
        self.assertEqual(path, release.cycle.ROOT/'example/Example')
        self.assertEqual(release.baseline(['1.0'])[0], 'Saku 1.0')
        with self.assertRaises(ValueError):
            release.baseline(['1.0', 'Other\t../outside'])

    def test_candidate_identity(self):
        """別名の候補を指定でき、朔の従来の呼び出しも維持する。"""
        # why: 試作を一律に朔の次版と呼んで対局を拒否するのを防ぐ。
        self.assertEqual(release.candidate_name('Saku 1.0', 'Example 2.0'), 'Example 2.0')
        self.assertEqual(release.candidate_name('Saku 1.0', None), 'Saku 1.1')
        with self.assertRaises(ValueError):
            release.candidate_name('Example 2.0', None)


class ReplayTest(unittest.TestCase):
    """登録後の棋譜再検査に限り旧版を選べる。"""

    def test_previous(self):
        """過去の比較相手を登録名で復元する。"""
        # why: 世代交代で同じ棋譜の検証相手が変わるとハッシュ照合できない。
        lines = ['1.0', 'Saku 1.1\tsaku-1.1/Saku', 'Other\tother/Other']
        for name, path in [('Saku 1.0','saku/Saku'),('Saku 1.1','saku-1.1/Saku')]:
            self.assertEqual(release.replay_base(lines, name, 0), (name,release.cycle.ROOT/path))
        for name, games in [('Saku 1.0',16), ('不明',0)]:
            with self.assertRaises(ValueError):
                release.replay_base(lines, name, games)
