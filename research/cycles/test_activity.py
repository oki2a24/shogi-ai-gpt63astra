"""活動記録と連続予備対局の終了条件を検査する。"""
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
import activity


class SessionTest(unittest.TestCase):
    """対局1組の完了と作業枠の終了を分け、再開時も記録を保持する。"""

    def setUp(self):
        """独立した活動記録と2組の予定を用意する。"""
        # why: 実際の活動記録や棋譜を書き換えず境界を検査する。
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.log = Path(tmp.name)/'activity.json'
        activity.start(self.log,100)
        self.jobs = [('a', 722, 'A'), ('b', 730, 'B')]

    def test_continue(self):
        """最初の敗退後も続け、2組とも終わっても余裕があれば終了を拒む。"""
        # why: リストの末尾を活動枠の終端と取り違えない。
        with patch.object(activity,'pilot',side_effect=['打ち切り','通過']) as play, patch(
                'activity.now',side_effect=[940,1000,1001,1061,1062]):
            self.assertEqual(activity.run(self.log,self.jobs,'開発'),3)
            self.assertEqual(play.call_count,2)
        self.assertEqual(activity.read(self.log), (100,[[940,1000],[1001,1061]]))
        with patch.object(activity,'now',return_value=1240):
            self.assertEqual(activity.run(self.log,[],'開発'),0)
        with self.assertRaises(FileExistsError):
            activity.start(self.log,1300)

    def test_stop(self):
        """残り3分なら最初の1局も投入しない。"""
        # why: 候補の切替時に時間を初期化しない。
        with patch.object(activity,'pilot') as play, patch.object(activity,'now',return_value=1120):
            self.assertEqual(activity.run(self.log,self.jobs,'開発'),0)
            play.assert_not_called()

    def test_failed(self):
        """失敗した対局の待機を記録し後続の投入を止める。"""
        # why: エラーを候補敗退と解釈せず同じ棋譜から復旧する。
        with patch.object(activity,'pilot',side_effect=ValueError) as play, patch.object(
                activity,'now',side_effect=[200,210]):
            with self.assertRaises(ValueError):
                activity.run(self.log,self.jobs,'開発')
            self.assertEqual(play.call_count,1)
        self.assertEqual(activity.read(self.log),(100,[[200,210]]))

    def test_completed_pilot(self):
        """開発局面を割り当てた候補を再開しても予備戦で戻る。"""
        # why: 同じ起動指示で開発戦を勝手に消費しない。
        from unittest.mock import Mock
        import release
        folder = self.log.parent
        player = Mock(return_value=[])
        with patch.object(release.cycle,'schedule',return_value={}), patch.object(
                release.cycle,'run',player), patch.object(release,'judge',return_value='通過'):
            result = release.advance(folder,Path('A'),722,16,'Saku 1.1','Saku 1.2',
                                     Path('B'),pilot_only=True)
        self.assertEqual(result,'通過')
        player.assert_called_once()

    def test_already_rejected(self):
        """開発済みの候補は後続の判定まで再生し再投入を防ぐ。"""
        # why: 予備で勝ったが開発で負けた候補を次の開発先に戻さない。
        import release
        folder = self.log.parent
        (folder/'dev1.jsonl').write_text('')
        with patch.object(release.cycle,'schedule',return_value={}), patch.object(
                release.cycle,'run',return_value=[]) as play, patch.object(
                release,'judge',side_effect=['通過','打ち切り']), patch.object(
                release,'stage_plan',return_value=({},[])):
            result = release.advance(folder,Path('A'),722,16,'Saku 1.1','Saku 1.2',
                                     Path('B'),pilot_only=True)
        self.assertEqual(result,'打ち切り')
        self.assertEqual(play.call_count,2)
        self.assertTrue(all(call.args[3] is False for call in play.call_args_list))
