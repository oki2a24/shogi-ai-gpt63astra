"""標準入出力だけから検証する。時刻は送信直前から計る。"""
from pathlib import Path
import os
import select
import subprocess
import time
import unittest


class Session(unittest.TestCase):
    """1テストごとに新しいUSIプロセスを検査する。"""

    def setUp(self):
        """インストール先と作業ディレクトリを意図的に変える。"""
        path = Path(os.environ.get('ENGINE', Path(__file__).resolve().parents[1] / 'Hayate'))
        self.process = subprocess.Popen([path.resolve()], cwd='/', stdin=subprocess.PIPE,
                                        stdout=subprocess.PIPE, bufsize=0)
        self.pending = bytearray()
        self.send('usi')
        self.ident = self.read('usiok')
        self.send('setoption name USI_Hash value 4', 'isready')
        self.read('readyok')
        self.send('usinewgame')

    def tearDown(self):
        """探索中でも正常に終了するかを調べる。"""
        self.send('quit')
        self.assertEqual(self.process.wait(timeout=2), 0)
        self.process.stdin.close()
        self.process.stdout.close()

    def send(self, *commands):
        """改行区切りでコマンドをまとめて渡す。"""
        self.process.stdin.write(('\n'.join(commands)+'\n').encode())

    def read(self, target, timeout=3):
        """指定の応答まで、GUIが観測できる行を読み込む。"""
        limit = time.monotonic()+timeout
        result = []
        while True:
            while b'\n' not in self.pending:
                self.assertTrue(select.select([self.process.stdout], [], [],
                                              max(0, limit-time.monotonic()))[0], result)
                data = os.read(self.process.stdout.fileno(), 65536)
                self.assertTrue(data, result)
                self.pending.extend(data)
            line, _, self.pending = self.pending.partition(b'\n')
            result.append(line.decode())
            if result[-1].startswith(target):
                return result

    def test_sequence(self):
        """USI初期化、局面、候補、節点数指定を併用する。"""
        # why: GUIが指定した候補の外に定跡や中断時の手が漏れないようにする。
        self.assertTrue(any(x.startswith('id name Hayate') for x in self.ident))
        self.send('position startpos moves 7g7f', 'go nodes 1200 searchmoves 8c8d')
        lines = self.read('bestmove')
        self.assertEqual(lines[-1].split()[1], '8c8d')
        info = [x.split() for x in lines if x.startswith('info depth ')]
        self.assertTrue(info)
        self.assertLessEqual(int(info[-1][info[-1].index('nodes')+1]), 1200)
        self.send('position startpos moves 7g7f 7g7f', 'go depth 2 searchmoves 3c3d')
        self.assertIn('invalid', self.read('info string')[-1])
        self.assertEqual(self.read('bestmove')[-1].split()[1], '3c3d')

    def test_ponder_option(self):
        """予想応手の出力をUSI_Ponderで切り替える。"""
        # why: 予測読みを使わないGUIへは最善手だけを返し、設定を有効にしたら合法な予想応手を付ける。
        for setting in (None, 'true', 'false'):
            if setting:
                self.send('setoption name USI_Ponder value '+setting)
            self.send('position startpos', 'go depth 4 searchmoves 7g7f')
            lines = self.read('bestmove')
            pv = lines[-2].split(' pv ')[1].split()
            expected = 'bestmove 7g7f'
            if setting == 'true':
                expected += ' ponder '+pv[1]
            self.assertEqual(lines[-1], expected)

    def test_wait_and_stop(self):
        """無限解析と予測読みから正確に一度だけ答えを返す。"""
        # why: 探索が早く終わっても先に返すと、GUIの次の指示がずれる。
        for mode, end in [('infinite', 'stop'), ('ponder movetime 120', 'ponderhit')]:
            self.send('position startpos', f'go {mode} depth 2 searchmoves 2g2f')
            self.read('info depth 2')
            self.assertFalse(self.pending)
            self.assertFalse(select.select([self.process.stdout], [], [], .02)[0])
            self.send(end)
            self.assertEqual(self.read('bestmove')[-1].split()[1], '2g2f')
        self.send('go infinite', 'stop', 'isready')
        self.assertEqual(sum(x.startswith('bestmove ') for x in self.read('readyok')), 1)
        self.send('go infinite')

    def test_clock(self):
        """対局時計を外から計測する。"""
        # why: 秒読みと加算を混同したり相手の持ち時間を使うと時間切れになる。
        self.send('setoption name UseBook value false', 'position startpos moves 7g7f')
        for command, limit in [('movetime 150',150), ('btime 88888 wtime 0 byoyomi 100',100),
                               ('btime 9999 wtime 100 winc 5000',100),
                               ('btime 1000 wtime 10000 byoyomi 200',1500)]:
            start = time.monotonic()
            self.send('go '+command)
            lines = self.read('bestmove')
            self.assertLess((time.monotonic()-start)*1000, limit, command)
            self.assertNotIn('resign', lines[-1])
            self.assertTrue(any(' pv ' in x for x in lines))
        self.send('go byoyomi 0')
        self.assertNotIn('resign', self.read('bestmove', .15)[-1])
        self.send('go btime 0 wtime 0')
        self.assertNotIn('resign', self.read('bestmove', .2)[-1])

    def test_forced(self):
        """唯一の指し手を時計ありの場合だけ即答する。"""
        # why: 選択の余地がないときは次の局面のために持ち時間を残す。
        self.send('position sfen 8k/7G1/9/9/9/9/9/9/K8 w - 1', 'go btime 60000 wtime 60000')
        self.assertEqual(self.read('bestmove', .2)[-1], 'bestmove 1a2b')
        self.send('go depth 2')
        self.assertTrue(any('depth 2 ' in x for x in self.read('bestmove')))

    def test_ready_during_ponder(self):
        """同期要求が探索終了の指示にならないことを確かめる。"""
        # why: 予測読みの途中でGUIと同期してもponderhitへの応答を失わないようにする。
        self.send('position startpos', 'go ponder movetime 100', 'isready')
        self.assertFalse(any('bestmove' in x for x in self.read('readyok')))
        self.send('ponderhit')
        self.read('bestmove', .3)

    def test_book(self):
        """解析時と候補制限時には内蔵定跡を使わない。"""
        # why: 初手から検討できるようにし、GUIの禁止手が定跡から選ばれるのを防ぐ。
        self.send('position startpos', 'go byoyomi 500')
        self.assertEqual(self.read('bestmove')[-1], 'bestmove 7g7f')
        self.send('go depth 3')
        self.assertTrue(any('depth 3 ' in x for x in self.read('bestmove')))
        self.send('go movetime 100 searchmoves 2g2f')
        self.assertEqual(self.read('bestmove')[-1].split()[1], '2g2f')
        self.send('setoption name UseBook value false', 'go movetime 120')
        self.assertTrue(any('info depth ' in x for x in self.read('bestmove')))

    def test_tsume(self):
        """詰将棋の結果を通常の探索と区別する。"""
        # why: 詰みの確定、不詰、打ち切りでそれぞれ異なる応答をGUIが期待する。
        self.send('position startpos', 'go mate 300')
        self.assertEqual(self.read('checkmate')[-1], 'checkmate nomate')
        puzzle = '3lkl3/3p1p3/4b4/3NR4/9/9/9/9/K8 b l 1'
        self.send('position sfen '+puzzle, 'go mate infinite')
        line = self.read('checkmate')[-1].split()[1:]
        self.assertEqual(len(line), 3)
        self.send('go movetime 250')
        moves = self.read('bestmove')
        self.assertIn(' score mate 3 ', moves[-2])
        self.assertEqual(moves[-1].split()[1], line[0])
        self.send('position sfen 4k4/9/9/9/9/9/9/9/K8 b RBSGrbsg 1', 'go mate infinite', 'stop')
        self.assertEqual(self.read('checkmate', .4)[-1], 'checkmate timeout')

    def test_terminal(self):
        """合法手なしと入玉宣言を区別する。"""
        # why: 入玉条件を満たすときだけUSIで勝利を宣言する。
        for sfen, expected in [('7lk/7pG/7S1/9/9/9/9/9/K8 w - 1', 'resign'),
                               ('RBGSKGSBR/PP7/9/9/9/9/9/9/4k4 b 2P 1', 'win')]:
            self.send('position sfen '+sfen, 'go movetime 100')
            self.assertEqual(self.read('bestmove')[-1], 'bestmove '+expected)


if __name__ == '__main__':
    unittest.main()
