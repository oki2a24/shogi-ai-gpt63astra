"""大標本の分割・再開・深読み順を検査する。"""
from pathlib import Path
import tempfile
import unittest

import batch
import deep
import probe


class Batches(unittest.TestCase):
    """測定の順番や組数で比較対象が変わるのを防ぐ。"""

    def test_groups(self):
        """両群を上限まで同数ずつ無作為に採り、相違から交互に並べる。"""
        # why: 相違群だけを深く読んだり先頭の世代だけを選んだりしない。
        rows = []
        for i in range(3000):
            row = dict(id=i, ply=0, turn=0, flags=[], history='')
            for cap in probe.BUDGETS:
                move = '2g2f' if cap == 160000 and i % 2 else '7g7f'
                row[str(cap)] = dict(move=move, kind='cp')
            rows.append(row)
        plan = deep.balanced(rows, 1000)
        self.assertEqual(plan, deep.balanced(rows, 1000))
        self.assertEqual(len({r['id'] for r in plan}), 2000)
        self.assertEqual(len(plan), 2000)
        for j, row in enumerate(plan):
            self.assertEqual(row['group'], 'same' if j % 2 else 'different')
            self.assertNotEqual(row['id'] % 2, j % 2)
        rows[1]['2170']['kind'] = 'incomplete'
        self.assertIn('incomplete', deep.balanced(rows[:3], 1000)[0]['flags'])
        self.assertEqual(rows[1]['flags'], [])

    def test_plan(self):
        """抽出の識別値が違う計画を拒む。"""
        # why: 別の標本から得た結果を同じ組番号で追記しない。
        with tempfile.TemporaryDirectory() as tmp:
            work = Path(tmp)
            (work / 'plan.jsonl').write_text('{}\n')
            with self.assertRaises(ValueError):
                batch.plan(work, 'base')

    def test_parts(self):
        """末尾の端数を維持し、組の欠落と順序違いを検出する。"""
        # why: 先に完了した組だけで次段階の選別に進むのを防ぐ。
        with tempfile.TemporaryDirectory() as tmp:
            work = Path(tmp)
            rows = [dict(id=i, history='7g7f') for i in range(3)]
            parts = batch.parts(work, rows, 2)
            self.assertEqual([len(group) for _, group in parts], [2, 1])
            conditions = ((2170, None),)
            self.assertEqual(probe.run(*parts[1], conditions), 1)
            with self.assertRaises(ValueError):
                batch.complete(parts, conditions)
            self.assertEqual(probe.run(*parts[0], conditions), 2)
            self.assertEqual([r['id'] for r in batch.complete(parts, conditions)], [0, 1, 2])
            self.assertEqual(batch.complete(parts, conditions, jobs=2),
                             batch.complete(parts, conditions))
            with self.assertRaises(ValueError):
                batch.complete(batch.parts(work, rows[::-1], 2), conditions)


if __name__ == '__main__':
    unittest.main()
