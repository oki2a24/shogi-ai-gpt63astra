# 朔との調整戦

霞側からの成績。開始番号50〜55を各先後、1手205 ms、通信余裕120 ms、両者定跡なし、置換表64 MiB、探索各1スレッド、1組最大4局並列、上限256応答。自己対局や他の候補との同時実行もあり、速度差の純粋な測定ではない。平均深さは応答に付いた完了深さで投了等の0を含む。時間切れ・反則なし。引き分け1局は千日手。

| 候補 | 主な差分 | 勝 | 敗 | 分 | 平均深さ |
|---|---|---:|---:|---:|---:|
| [base](tune-base.jsonl) | 学習前 | 0 | 12 | 0 | 6.35 |
| [firstAI](tune-first.jsonl) | 第1世代 | 0 | 12 | 0 | 6.28 |
| [prune](tune-prune.jsonl) | 静止探索入口の詰み、後順位の削減 | 0 | 12 | 0 | 6.97 |
| [history](tune-history.jsonl) | 応手履歴、王手優先、評価補正、玉周辺の走査短縮 | 0 | 12 | 0 | 7.34 |
| [speed](tune-speed.jsonl) | 評価の再利用、王手回避の絞り込み、浅い枝の削減 | 1 | 11 | 0 | 8.66 |
| [see](tune-see.jsonl) | 交換を再帰評価、浅い探索の削減量を変更 | 2 | 10 | 0 | 9.39 |
| [second](tune-second.jsonl) | seeに第2世代 | 0 | 12 | 0 | 9.32 |
| [contextAI](tune-contextAI.jsonl) | 第2世代に駒同士の利き、玉からの距離別の支え、相手の持駒別の圧力 | 1 | 11 | 0 | 9.03 |
| [scaledAI](tune-scaledAI.jsonl) | 第2世代の手番補正を15、駒種補正を40%、他を82%に縮小 | 1 | 11 | 0 | 9.09 |
| [attack](tune-attack.jsonl) | seeに主変化の接触詰み、唯一応手の延長など | 0 | 12 | 0 | 8.77 |
| [thirdAI](tune-thirdAI.jsonl) | seeにUSI修正と第3世代 | 1 | 10 | 1 | 9.44 |
| [eff](tune-eff.jsonl) | USI修正後に静止評価の下限を保存し削減を強化 | 0 | 12 | 0 | 10.05 |
| [mixAI](tune-mixAI.jsonl) | USI修正後に第1・3世代を平均 | 0 | 12 | 0 | 9.14 |

1組6局面で差は小さく、効果の因果関係や再現性は未確定。最も勝ち数が多いseeの探索と第1世代を選び、通信とUSI手の読み取りを修正した版を提出した。提出成績とは合算しない。固定節点の例は [firstAI](bench-first.txt)、[see](bench-see.txt)、[eff](bench-eff.txt)。各候補の bench-*.txt（baseを除く）は平手と調整先頭局の途中7局面に各10万節点を指定したときの最終完了反復。

## 候補の再構成

[全13本の識別情報](tune.sha) ・ [ハッシュ再照合](rebuilt-trials.txt) ・ [再ビルド](../tools/trials.sh)。kasumi で下記を実行する。出力した作業用ディレクトリに各候補の実行ファイルが残る。初回は base を別名でリンクしてハッシュが一致せず、元の名前 Kasumi でリンクしてからコピーすることで解消した。

```sh
sh tools/trials.sh
# 直近の再構成先にある see を例に調整戦を再実行
dir=$(ls -dt build/versions.* | head -1)
python3 tests/arena.py "$dir/see" Saku 50 6 205 120 0 4 >build/retest.jsonl
python3 tests/bench.py "$dir/see"
```
