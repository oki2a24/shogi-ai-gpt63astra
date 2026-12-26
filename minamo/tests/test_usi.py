"""将棋GUIの視点で外部プロセスの応答を確認する。"""
import os
import queue
import subprocess
import threading
import time
import unittest
from pathlib import Path

from referee import Position

ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(os.getenv('MINAMO_EXE', ROOT / 'Minamo')).resolve()


class Client(unittest.TestCase):
    """応答待ちの読み取りを分離し、思考中のコマンドにも期限を設ける。"""

    def setUp(self):
        """実行ファイルのある場所とは別のディレクトリから起動する。"""
        self.engine = subprocess.Popen([ENGINE], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                       text=True, cwd=ROOT.parent)
        self.lines = queue.Queue()

        def pump():
            for line in self.engine.stdout:
                self.lines.put(line.strip())
            self.lines.put(None)
        self.reader = threading.Thread(target=pump)
        self.reader.start()

    def tearDown(self):
        """思考の有無によらず終了できることを検証する。"""
        try:
            if self.engine.poll() is None:
                self.send('quit')
            self.assertEqual(self.engine.wait(timeout=2), 0)
        finally:
            if self.engine.poll() is None:
                self.engine.kill()
                self.engine.wait()
            self.reader.join()
            self.engine.stdout.close()
            self.engine.stdin.close()

    def send(self, text):
        """複数行のコマンドもまとめて送信する。"""
        self.engine.stdin.write(text + '\r\n')
        self.engine.stdin.flush()

    def until(self, prefix, timeout=2):
        """応答を末尾まで蓄積し、途中終了や時間切れを検出する。"""
        result = []
        end = time.monotonic()+timeout
        while True:
            try:
                line = self.lines.get(timeout=max(0, end-time.monotonic()))
            except queue.Empty:
                self.fail(f'{prefix} の受信が時間切れ {result[-2:]}')
            self.assertIsNotNone(line)
            result.append(line)
            if line.startswith(prefix):
                return result

    def ready(self):
        """初期化と新規対局を行い、応答後に時計を測れるようにする。"""
        self.send('setoption name USI_Hash value 8\nsetoption name UseBook value false\nisready')
        self.until('readyok')
        self.send('usinewgame\nisready')
        self.until('readyok')

    def test_handshake(self):
        """起動、対局準備、連続した対局を検証する。"""
        # why: 初期化応答やオプション宣言の欠落でGUIがエンジンを登録できなくなる。
        self.send('usi')
        result = self.until('usiok')
        self.assertTrue(any(s.startswith('id name Minamo') for s in result))
        self.assertTrue(any(s.startswith('option name USI_Hash ') for s in result))
        self.assertIn('option name MoveOverhead type spin default 60 min 1 max 5000', result)
        self.ready()
        self.send('gameover draw\nusinewgame\nposition startpos\ngo depth 3')
        reply = self.until('bestmove ')
        self.assertRegex(reply[-2], r'^info depth 3 .*score cp .* pv ')
        for line in reply:
            if ' pv ' in line:
                p = Position()
                for m in line.split(' pv ')[1].split():
                    p = p.play(m)
        Position().play(reply[-1].split()[1])

    def test_invalid_sequence(self):
        """手順の途中で失敗した場合に局面が一部だけ更新されるのを防ぐ。"""
        # why: 直前の有効な局面を維持して反則手を指さない。
        self.ready()
        self.send('position startpos moves 7g7f 3c3d\nposition startpos moves 2g2f 3c3d P*2h')
        self.until('info string invalid')
        self.send('go searchmoves 8h2b+ nodes 1')
        self.assertEqual(self.until('bestmove ')[-1], 'bestmove 8h2b+')
        self.send('position sfen 7lk/7p1/7G1/9/9/9/9/9/K8 b G 1 moves G*1b\ngo depth 2')
        self.assertEqual(self.until('bestmove ')[-1], 'bestmove resign')
        self.send('position sfen K8/LLLLSSSSG/4G4/9/9/9/9/9/8k b 2RB3P 1\ngo depth 1')
        self.assertEqual(self.until('bestmove ')[-1], 'bestmove win')

    def test_book(self):
        """通常対局の定跡と、解析や限定探索を使い分ける。"""
        # why: 解析で定跡を即答したり、GUIが禁止した着手を選んだりしない。
        self.send('usi')
        self.assertTrue(any(s.startswith('option name UseBook type check default true')
                            for s in self.until('usiok')))
        self.send('isready')
        self.until('readyok')
        self.send('position startpos\ngo byoyomi 500')
        line = self.until('bestmove ')
        self.assertIn('info string book 2g2f', line)
        self.assertEqual(line[-1], 'bestmove 2g2f')
        self.send('go movetime 100 searchmoves 7g7f')
        self.assertEqual(self.until('bestmove ')[-1], 'bestmove 7g7f')
        self.send('go depth 2')
        self.assertIn('info depth 2 ', self.until('bestmove ')[-2])
        self.send('setoption name UseBook value false\ngo movetime 100')
        self.assertIn('info depth ', self.until('bestmove ')[-2])

    def test_mate(self):
        """詰将棋の解答、不詰、通常対局での詰み読みを区別する。"""
        # why: 通常のbestmoveや未証明の詰みを詰将棋の解答として返すとGUIが誤動作する。
        self.ready()
        self.send('position startpos\ngo mate 200')
        self.assertEqual(self.until('checkmate ', 0.6)[-1], 'checkmate nomate')
        puzzle = '3lkl3/3p1p3/4b4/3NR4/9/9/9/9/K8 b l 1'
        self.send('position sfen '+puzzle+'\ngo mate infinite')
        line = self.until('checkmate ', 1)[-1].split()[1:]
        self.assertEqual(len(line), 3)
        p = Position(puzzle)
        for i, m in enumerate(line):
            p = p.play(m)
            if i % 2 == 0:
                self.assertTrue(p.checked())
        self.assertTrue(p.lost())
        self.send('go movetime 300')
        report = self.until('bestmove ')
        self.assertIn(' score mate 3 ', report[-2])
        self.assertEqual(report[-1], 'bestmove '+line[0])
        self.send('go searchmoves 9i8i movetime 60')
        self.assertEqual(self.until('bestmove ')[-1], 'bestmove 9i8i')

    def test_abort_mate(self):
        """詰み探索に対する中断指示が速やかに届くことを確かめる。"""
        # why: 王手が多い局面の中断時に誤った不詰を報告しない。
        self.ready()
        self.send('position sfen 4k4/9/9/9/9/9/9/9/K8 b RBSGrbsg 1')
        self.send('go mate infinite\nstop')
        self.assertEqual(self.until('checkmate ', 0.5)[-1], 'checkmate timeout')

    def test_only_reply(self):
        """唯一の合法手には待たずに応じ、解析モードでは探索を続ける。"""
        # why: 応手の比較ができない場面で貴重な持ち時間を消費しない。
        self.ready()
        sfen = '8k/7G1/9/9/9/9/9/9/K8 w - 1'
        self.assertEqual([m for m, _ in Position(sfen).options()], ['1a2b'])
        self.send('position sfen '+sfen+'\ngo btime 60000 wtime 60000')
        self.assertEqual(self.until('bestmove ', 0.3)[-1], 'bestmove 1a2b')
        self.send('go depth 2')
        self.assertIn('info depth 2 ', self.until('bestmove ')[-2])

    def test_clock(self):
        """固定、秒読み、加算の時間と即時応答を検査する。"""
        # why: 後手番で先手の持ち時間を使ったり、使い切りを無制限と誤認しない。
        self.ready()
        self.send('position startpos moves 2g2f')
        for clock in ['movetime 250','btime 60000 wtime 0 byoyomi 250',
                      'btime 60000 wtime 250 winc 1000', 'byoyomi 0']:
            t0 = time.monotonic()
            self.send('go '+clock)
            reply = self.until('bestmove ', 0.6)
            elapsed = time.monotonic()-t0
            self.assertLess(elapsed, 0.25 if clock != 'byoyomi 0' else 0.10)
            Position().play('2g2f').play(reply[-1].split()[1])
            if clock != 'byoyomi 0':
                self.assertTrue(any(' nodes ' in line and ' pv ' in line for line in reply))

    def test_overhead(self):
        """実際の対局時計にも宣言した待ち時間を反映する。"""
        # why: 300ミリ秒の対局で30ミリ秒以上の遅延が起きたので既定の余裕を広げる。
        self.ready()
        for _ in range(3):
            start = time.monotonic()
            self.send('position startpos\ngo movetime 300')
            self.until('bestmove ')
            self.assertLess(time.monotonic()-start, 0.3)

    def test_interruption(self):
        """解析・先読み中と停止直後の応答を検証する。"""
        # why: GUIが待つまでbestmoveを出さず、停止と再開でも二重応答を防ぐ。
        self.ready()
        self.send('position startpos\ngo infinite')
        self.until('info depth 2')
        self.send('stop')
        Position().play(self.until('bestmove ', 0.5)[-1].split()[1])
        self.send('go ponder movetime 120')
        time.sleep(0.18)
        self.send('isready')
        self.assertFalse(any(s.startswith('bestmove') for s in self.until('readyok')))
        self.send('ponderhit')
        self.until('bestmove ', 0.5)
        for _ in range(5):
            self.send('go infinite\nstop\nisready')
            result = self.until('readyok')
            self.assertEqual(sum(s.startswith('bestmove') for s in result), 1)
        self.send('go infinite')


if __name__ == '__main__':
    unittest.main()
