"""抽出数、棋譜の分離、手番と重複の判定を検査する。"""
from collections import Counter
import json
import unittest

import sample


class Sampling(unittest.TestCase):
    """探索結果を参照せず、学習に使った局面だけを抽出する。"""

    def test_digest(self):
        """保存した識別値が違えば計測を開始しない。"""
        # why: 同じファイル名でも異なる世代の棋譜や係数を使うと再開できない。
        with self.assertRaises(ValueError):
            sample.verify_bytes('data.sha', 'build/g1', b'other')

    def test_identity(self):
        """反転では筋だけを入れ替え、手番・持駒・成りを維持する。"""
        # why: 手順や手数が異なる合流を二重に数えず、異なる手番や持駒を潰さない。
        pos = sample.Position('4k4/9/9/9/9/7+P1/9/9/4K4 b P2s 1')
        mirror = '4k4/9/9/9/9/1+P7/9/9/4K4 b P2s 9'
        self.assertEqual(sample.identity(pos), sample.identity(sample.Position(mirror)))
        for old, new in [(' b ', ' w '), ('P2s', 'Ps'), ('+P', 'P'), ('1+P7', '2+P6')]:
            other = sample.Position(mirror.replace(old, new))
            self.assertNotEqual(sample.identity(pos), sample.identity(other))

    def test_special(self):
        """王手、強制手、宣言可能、履歴中の同一局面を見分ける。"""
        # why: 同じ盤でも繰り返しに入った手を通常の評価教師に混ぜない。
        self.assertEqual(sample.classify(sample.Position(), False), [])
        self.assertEqual(sample.classify(sample.Position(), True), ['repeat'])
        forced = sample.Position('8k/7G1/9/9/9/9/9/9/K8 w - 1')
        self.assertEqual(set(sample.classify(forced, False)), {'check', 'forced'})
        win = sample.Position('GRBSKSBRG/P7P/9/9/9/9/9/9/4k4 b 2P 1')
        self.assertIn('declare', sample.classify(win, False))

    def test_replay(self):
        """手順から反復を判別し、千日手で終わった棋譜の続きを拒む。"""
        # why: 初手からの履歴を省くと、局面図だけでは反復回数を判別できない。
        loop = '5i5h 5a5b 5h5i 5b5a'.split()
        self.assertTrue(sample.replay(loop)[1])
        self.assertFalse(sample.replay(loop[:3])[1])
        with self.assertRaises(ValueError):
            sample.replay(loop * 3)

    def test_draw(self):
        """元の更新集合から1局1局面で各層の件数を満たす。"""
        # why: 境界のずれ、検証局や別検査局の混入、無効な教師の採用を検出する。
        rows = sample.draw()
        self.assertEqual(len(rows), 200)
        self.assertEqual(len({r['id'] for r in rows}), 200)
        excluded = {json.loads(line)['id'] for line in
                    (sample.HERE.parent / 'continuations.jsonl').read_text().splitlines()}
        keys, counts = set(), Counter()
        for r in rows:
            i, p = r['id'], r['ply']
            self.assertTrue(0 <= i < 32000 and i % 10 and i not in excluded)
            self.assertNotEqual(r['source_cp'], 32000)
            self.assertEqual(len(r['history'].split()), p)
            self.assertEqual(r['turn'], p % 2)
            self.assertEqual(r['generation'], 1 if i < 18000 else 2)
            self.assertEqual(r['mix'], 48 if i % 4 == 2 else 76)
            pos, _ = sample.replay(r['history'].split())
            pos.play(r['played'])
            self.assertEqual(pos.turn, r['turn'])
            keys.add(sample.identity(pos))
            counts[r['generation'], r['turn'], r['mix'], (p >= 40) + (p >= 90)] += 1
        self.assertEqual(len(keys), 200)
        for gen in (1, 2):
            for side in (0, 1):
                for mix, expected in [(48, [4, 4, 3]), (76, [13, 13, 13])]:
                    self.assertEqual([counts[gen, side, mix, k] for k in range(3)], expected)


if __name__ == '__main__':
    unittest.main()
