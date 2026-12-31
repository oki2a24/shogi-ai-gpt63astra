"""朔1.0の200局面を3通りの節点上限で読み、局面単位で保存・再開する。"""
import argparse
from contextlib import contextmanager
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import time
from unittest.mock import patch

import sample
from differential import compare
sys.path.insert(0, str(sample.ROOT / 'hayate/tests'))
import usi

BUDGETS = (2170, 20000, 160000)


def validate(result, pos, cap):
    """着手と主変化の一致、完了深さ、節点上限、全着手の合法性を検査する。"""
    pv = result['pv']
    if not pv or result['move'] != pv[0] or result['kind'] not in ('cp', 'mate'):
        raise ValueError(f'最善手、主変化または点数種別が不正: {result}')
    if not 0 < result['nodes'] <= cap or result['depth'] < 1 or type(result['score']) is not int:
        raise ValueError(f'探索量または評価値が不正: {result}')
    for move in pv:
        pos = pos.play(move)


def parse(lines, pos, cap):
    """最終完了反復の手番視点の点数と詰み手数を区別して読む。"""
    if len(lines) < 2 or any(line.startswith('info string invalid') for line in lines):
        raise ValueError(f'局面または完了反復が不正: {lines}')
    info = re.fullmatch(r'info depth (\d+) nodes (\d+) time \d+ nps \d+ '
                        r'score (cp|mate) (-?\d+) pv (.+)', lines[-2])
    best = re.fullmatch(r'bestmove (\S+)', lines[-1])
    if not info or not best:
        raise ValueError(f'応答不正: {lines[-2:]}')
    depth, nodes, kind, score, pv = info.groups()
    result = dict(move=best[1], depth=int(depth), nodes=int(nodes),
                  kind=kind, score=int(score), pv=pv.split())
    validate(result, pos, cap)
    return result


@contextmanager
def engine():
    """提出版だけを起動し、置換表64 MiB、定跡・予測読みなしに固定する。"""
    binary = sample.SAKU / 'Saku'
    sample.verify_bytes('engines.sha', 'Saku', binary.read_bytes())
    weights = 'src/patterns.inc'
    sample.verify_bytes('relearn.sha', weights, (sample.SAKU / weights).read_bytes())
    dialog = usi.Session()
    with patch.dict(os.environ, ENGINE=str(binary)):
        dialog.setUp()
    try:
        if 'id name Saku 1.0' not in dialog.ident:
            raise ValueError(dialog.ident)
        dialog.send('setoption name USI_Hash value 64', 'setoption name UseBook value false',
                    'setoption name USI_Ponder value false')
        yield dialog
    finally:
        dialog.tearDown()


def search(dialog, history, cap):
    """節点上限ごとに表と履歴学習を消し、実戦履歴は初手から与える。"""
    pos, _ = sample.replay(history.split())
    dialog.send('usinewgame', 'isready')
    dialog.read('readyok')
    dialog.send('position startpos moves ' + history, f'go nodes {cap}')
    return parse(dialog.read('bestmove', 10), pos, cap)


def load(path, plan):
    """先頭から標本と3条件がそろった行だけを再開に使う。"""
    rows = []
    if not path.exists():
        return rows
    for i, line in enumerate(path.read_text().splitlines()):
        row = json.loads(line)
        if i >= len(plan) or any(row.get(k) != v for k, v in plan[i].items()):
            raise ValueError(f'{i+1}行目で抽出条件または順序が不一致')
        pos, _ = sample.replay(row['history'].split())
        for cap in BUDGETS:
            if str(cap) not in row:
                raise ValueError(f'{i+1}行目で{cap}節点が未完了')
            validate(row[str(cap)], pos, cap)
        rows.append(row)
    return rows


def run(path, plan):
    """3条件を読み終えるたびに、同じディレクトリ内で結果を一括更新する。"""
    rows = load(path, plan)
    start = len(rows)
    if start == len(plan):
        return 0
    lines = [json.dumps(r, separators=(',', ':')) for r in rows]
    with engine() as dialog, tempfile.TemporaryDirectory(dir=path.parent) as tmp:
        checkpoint = Path(tmp) / 'progress.jsonl'
        for source in plan[start:]:
            row = dict(source)
            for cap in BUDGETS:
                row[str(cap)] = search(dialog, row['history'], cap)
            lines.append(json.dumps(row, separators=(',', ':')))
            checkpoint.write_text('\n'.join(lines) + '\n')
            checkpoint.replace(path)
    return len(lines) - start


def audit(path, plan):
    """独立審判で根の全合法手を照合し、USIを経由せず各探索を再現する。"""
    rows = load(path, plan)
    if len(rows) != len(plan):
        raise ValueError(f'未完了: {len(rows)}/{len(plan)}')
    build = sample.SAKU / 'build'
    legal = 0
    for row in rows:
        pos, _ = sample.replay(row['history'].split())
        lines = subprocess.check_output([build / 'enumerate-test'], text=True, timeout=5,
                                        input='startpos ' + row['history'] + '\n')
        legal += compare(pos, lines.splitlines()[-1])

    histories = ''.join(r['history'] + '\n' for r in rows)
    for cap in BUDGETS:
        lines = subprocess.check_output([build / 'measure', str(cap)], text=True, timeout=120,
                                        input=histories).splitlines()
        if len(lines) != len(rows):
            raise ValueError(f'{cap}節点の直接探索が不足')
        for row, line in zip(rows, lines):
            _, _, nodes, depth, raw, *pv = line.split()
            score = int(raw)
            kind = 'cp'
            if abs(score) > 30000:
                kind = 'mate'
                score = (31000 - abs(score)) * (1 if score > 0 else -1)
            r = row[str(cap)]
            if not (r['nodes'] <= int(nodes) <= cap and int(depth) == r['depth']
                    and (kind, score, pv) == (r['kind'], r['score'], r['pv'])):
                raise ValueError(f"直接探索と不一致: 局{row['id']} {cap}節点")
    return legal


def main():
    """先頭から指定件数まで計測または検査し、実時間と完了件数を報告する。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('path', type=Path, help='保存・再開するJSONL')
    parser.add_argument('--limit', type=int, default=200, help='先頭からの累計局面数')
    parser.add_argument('--verify', action='store_true', help='保存済みの全件を別経路で検査')
    args = parser.parse_args()
    if not 1 <= args.limit <= 200:
        parser.error('局面数は1〜200')
    start = time.monotonic()
    plan = sample.draw()[:args.limit]
    selected = time.monotonic()
    if args.verify:
        print(f'照合 {audit(args.path, plan)}合法手・{len(plan)*len(BUDGETS)}探索')
    else:
        print(f'新規 {run(args.path, plan)}局面')
    print(f'累計 {len(plan)}局面、抽出 {selected-start:.3f}秒、合計 {time.monotonic()-start:.3f}秒')


if __name__ == '__main__':
    main()
