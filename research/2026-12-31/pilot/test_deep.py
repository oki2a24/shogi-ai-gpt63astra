"""引き継いだ2群の抽出順と、候補を優先する条件を検査する。"""
import json
from pathlib import Path
import tempfile
import unittest

import deep


class Recheck(unittest.TestCase):
    """探索を追加する前に、対象と判定を固定する。"""

    def test_order(self):
        """各組の左が相違、右が一致で、初回の先頭2局から再開する。"""
        # why: 両群を別々の乱数で引いたり中断ごとに再抽出すると比較対象がずれる。
        plan = deep.select()
        self.assertEqual(len(plan), 150)
        self.assertEqual(len({r['id'] for r in plan}), 150)
        self.assertEqual([(r['id'], r['ply']) for r in plan[:2]], [(1283, 37), (332, 71)])
        self.assertEqual(plan, deep.select())
        for n, row in enumerate(plan):
            self.assertEqual(row['group'], 'different' if n % 2 == 0 else 'same')
            self.assertEqual(row['move20'] == row['a'], n % 2 == 1)

    def test_incomplete(self):
        """64万の対象がそろう前に候補比較を始めない。"""
        # why: 途中までの比較成績で対象や判定基準を変えない。
        with tempfile.TemporaryDirectory() as tmp:
            with self.assertRaises(ValueError):
                deep.comparisons(Path(tmp) / 'missing', [dict(id=1)])

    def test_split(self):
        """自由探索の手が割れた局面だけを、元の手と深い手の順で読む。"""
        # why: 同じ手への重複投資と候補の取り違えを検出する。
        plan = [dict(id=i, history='7g7f', a='8c8d', prior_mate=False) for i in (1, 2)]
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / 'deep.jsonl'
            with path.open('w') as out:
                for src, m in zip(plan, ('8c8d', '3c3d')):
                    r = dict(move=m, depth=1, kind='cp', score=35, nodes=33, pv=[m])
                    print(json.dumps({**src, '640000': r}), file=out)
            pairs = deep.comparisons(path, plan)
        self.assertEqual([(r['id'], r['a'], r['b']) for r in pairs], [(2, '8c8d', '3c3d')])

    def test_priority(self):
        """後手視点で150点以上よく、自由探索でも再選択した手だけを優先する。"""
        # why: 負の点数の大小、境界値、再逆転や詰みを強い優劣ラベルと誤認しない。
        row = dict(turn=1, flags=[], prior_mate=False, a='3c3d', b='8c8d')
        row['640000_a'] = dict(kind='cp', score=-350)
        row['640000_b'] = dict(kind='cp', score=-200)
        row['1280000'] = dict(kind='cp', move='8c8d')
        self.assertEqual(deep.verdict(row), 'priority')
        for score in (-201, -550):
            row['640000_b']['score'] = score
            self.assertNotEqual(deep.verdict(row), 'priority')
        row['640000_b']['score'] = -200
        for m in ('3c3d', '4c4d'):
            row['1280000']['move'] = m
            self.assertNotEqual(deep.verdict(row), 'priority')
        row['1280000']['move'] = '8c8d'
        for tag in ('640000_a', '640000_b', '1280000'):
            row[tag]['kind'] = 'mate'
            self.assertNotEqual(deep.verdict(row), 'priority')
            row[tag]['kind'] = 'cp'
        self.assertNotEqual(deep.verdict(dict(row, prior_mate=True)), 'priority')
        self.assertNotEqual(deep.verdict(dict(row, flags=['forced'])), 'priority')


if __name__ == '__main__':
    unittest.main()
