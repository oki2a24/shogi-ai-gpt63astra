"""大標本の抽出と分割の契約を検査する。"""
from collections import Counter
import json
import unittest

import sample
import scale


class Scale(unittest.TestCase):
    """200件ごとの構成と標本全体での分離を検査する。"""

    def test_batches(self):
        """異なる区間にも同じ割当を適用し、診断局と重複させない。"""
        # why: 途中まで処理する場合も、特定の世代や手番だけを先に観測しない。
        rows = scale.draw(2)
        self.assertEqual(len(rows), 400)
        excluded = {json.loads(s)['id'] for f in
                    (sample.HERE / 'results.jsonl', sample.HERE.parent / 'continuations.jsonl')
                    for s in f.read_text().splitlines()}
        self.assertEqual(len(excluded), 456)
        seen = set()
        for offset in (0, 200):
            counts = Counter()
            for row in rows[offset:offset+200]:
                i, p = row['id'], row['ply']
                self.assertTrue(0 <= i < 32000 and i % 10 and i not in excluded)
                excluded.add(i)
                self.assertNotEqual(row['source_cp'], 32000)
                pos, _ = sample.replay(row['history'].split())
                seen.add(sample.identity(pos))
                counts[i < 18000, p % 2, i % 4 == 2, (p >= 40) + (p >= 90)] += 1
            for first in (True, False):
                for turn in (0, 1):
                    for rare, target in [(True, [4, 4, 3]), (False, [13, 13, 13])]:
                        self.assertEqual([counts[first, turn, rare, k] for k in range(3)], target)
        self.assertEqual(len(seen), 400)

    def test_limits(self):
        """大標本の上限を超える指示を拒否する。"""
        # why: 標本不足に応じて診断用や検査用の局まで使い切るのを防ぐ。
        for count in (0, 101):
            with self.assertRaises(ValueError):
                scale.draw(count)


if __name__ == '__main__':
    unittest.main()
