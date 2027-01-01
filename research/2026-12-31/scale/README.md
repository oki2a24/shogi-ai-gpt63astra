# 朔1.0の2万局面と深読みの記録

[第3回の判断と引き継ぎ](../pilot/HANDOFF-03.md) ・ [抽出と再測定](../pilot/README.md#第3回の大標本) ・ [研究計画](../README.md)

| ファイル | 内容 | 件数 | 再開時の1組 |
|---|---|---:|---:|
| [base.jsonl.gz](base.jsonl.gz) | 更新局の実戦履歴と2,170・2万・16万節点 | 20,000 | 200 |
| [deep.jsonl.gz](deep.jsonl.gz) | 相違群と一致群を交互に64万節点 | 2,000 | 50 |
| [pairs.jsonl.gz](pairs.jsonl.gz) | 2候補を各64万節点、全候補を128万節点 | 540 | 10 |
| [priority.tsv](priority.tsv) | 候補順の学習を優先して試す例 | 142 | — |

JSONLは[これまでの記録形式](../pilot/README.md#測定と再開)のまま組番号順に連結し、gzipで圧縮した。すべての段階を局番号 `id` で結合できる。`ply` は実戦でその局面までに指した手数。`turn` は0が先手、1が後手。通常点はすべて局面の手番側から見た値。反復が一度も完了しなかった記録は `kind` が `incomplete` で評価値は欠測。

優先表の `row` は展開後の `pairs.jsonl` の行番号（1始まり）。`a` が16万節点の手、`b` が64万節点の手で、`cp_a`・`cp_b` はそれぞれを根で指定したときの64万節点の値。`delta` は `cp_b − cp_a`。[判定関数](../pilot/deep.py)で特殊局面・詰み表示・未完了を外し、差が150点以上あり、自由探索128万節点でも `b` を選んだ行だけを載せた。手の正しさや勝率の改善は未確定。新規検査局には使わない。

## 保存した結果の検査と再開

リポジトリ直下から実行する。作業ディレクトリは空のものを使う。元の学習用棋譜から標本を再抽出し、保存済みの探索結果を組ごとに戻す。識別値は [SHA256SUMS](SHA256SUMS) に記録してある。

```sh
pilot=research/2026-12-31/pilot
src=research/2026-12-31/scale
(cd "$src" && shasum -a 256 -c SHA256SUMS)
work=$(mktemp -d)
python3 -B "$pilot/scale.py" > "$work/plan.jsonl"
python3 -B - "$src" "$work" <<'PY'
import gzip
from pathlib import Path
import sys

src, work = map(Path, sys.argv[1:])
for name, size in [('base', 200), ('deep', 50), ('pairs', 10)]:
    part = work / name
    part.mkdir()
    with gzip.open(src / f'{name}.jsonl.gz') as f:
        rows = f.readlines()
    for start in range(0, len(rows), size):
        with (part / f'{start//size:02d}.jsonl').open('xb') as out:
            out.writelines(rows[start:start+size])
PY
make -C saku build/measure build/enumerate-test
python3 -B "$pilot/batch.py" "$work" base --verify --start 0 --stop 1
```

上の例は先頭200件を検査する。全件の照合では `--start` と `--stop` を外し、`base`、`deep`、`pairs` の順に実行する。`--jobs` は同時に処理する組数。長い測定は時間内に終えられる組数に分ける。保存済みの組を再開するには同じ作業先で `--verify` を外す。最初から測り直す場合は新規の作業先に `plan.jsonl` だけを作り、上の展開は省く。
