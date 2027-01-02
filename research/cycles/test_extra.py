"""追加開始の割当と過去の集合からの独立性を検査する。"""
from collections import Counter
import json
import unittest
import extra


class ExtraTest(unittest.TestCase):
    """先後の分岐後に同一局面や鏡像を再利用しない。"""

    def test_extra(self):
        """追加256開始を平手から再生し、8戦型の巡回と重複を検査する。"""
        # why: 過去の調整に使った局面との合流を本判定から除外する。
        rows = list(extra.draw())
        saved = (extra.here / "extra.jsonl").read_text().splitlines()
        self.assertTrue(rows == list(map(json.loads, saved)))
        self.assertEqual([r['index'] for r in rows], list(range(418,674)))
        self.assertEqual([r['family'] for r in rows], list(extra.openings.FAMILIES)*32)
        for i in range(8):
            edges = Counter(tuple(r['opening'].split()[-8:-6]) for r in rows[i::8])
            self.assertEqual(sorted(edges.values()), [8]*4)
        seen = set()
        for line in extra.openings.league.starts:
            seen.add(extra.openings.sample.replay(line.split())[0].key())
        for row in list(map(json.loads,extra.openings.FILE.read_text().splitlines())) + rows:
            words = row['opening'].split()
            self.assertEqual(row['branch'].split(), words[:-4])
            for length in range(len(words)-4,len(words)+1):
                pos, repeated = extra.openings.sample.replay(words[:length])
                self.assertFalse(repeated)
                self.assertTrue(pos.key() not in seen, row["index"])
                seen.add(pos.key())
                mirror = frozenset(((10-x,y),v) for (x,y),v in pos.board.items())
                seen.add((pos.turn,mirror,frozenset(pos.hand.items())))
            self.assertFalse(pos.checked() or pos.declare() or pos.lost())

    def test_pilots(self):
        """追加予備戦の全開始を再現し、開発用の残数も検証する。"""
        # why: 予備の補充で将来の開発・本判定の枝元を消費しない。
        rows = list(extra.pilots())
        self.assertEqual([r['index'] for r in rows], list(range(674,738)))
        self.assertEqual([r['family'] for r in rows], list(extra.openings.FAMILIES)*8)
        saved = (extra.here / "pilots.jsonl").read_text().splitlines()
        self.assertTrue(rows == list(map(json.loads, saved)))
        prior = (extra.here / 'extra.jsonl').read_text().splitlines()
        seen = set()
        for row in list(map(json.loads, prior)) + rows:
            words = row['opening'].split()
            self.assertEqual(row['branch'].split(), words[:-4])
            for n in range(len(words)-4, len(words)+1):
                pos, repeated = extra.openings.sample.replay(words[:n])
                self.assertFalse(repeated)
                self.assertTrue(pos.key() not in seen, row['index'])
                seen.add(pos.key())
                mirror = frozenset(((10-x,y),v) for (x,y),v in pos.board.items())
                seen.add((pos.turn,mirror,frozenset(pos.hand.items())))
            self.assertFalse(pos.checked() or pos.declare() or pos.lost())
