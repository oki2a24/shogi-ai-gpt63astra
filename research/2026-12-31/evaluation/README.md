# B　評価学習の教師を変える

[期限と終了条件](../README.md#今回の強化をいつ判定しどこで終えるか) ・ [前段のA](../order/README.md)

## 比較前に固定する条件

- 第3回の2万件から、3条件すべてで通常点かつ特殊局面でない19,211局面だけを使う。1局1局面で直前の全手順を復元する。両学習で異なるのは最後の1手に付ける教師の通常点だけ。浅い版は2,170節点、深い版は16万節点。勝敗は元の自己対局と同じ先手視点、点数はその手番視点。
- 朔1.0の整数係数を共通の初期値にして既存の[学習器](../../../saku/tools/fit.cpp)で4周だけ更新し、4周の係数を平均して整数化する。乱数種910055。勝敗の混合率は序盤0.40から終盤0.79、平滑化は0。離れた局面の連結、検査結果を見ての周回数選択、再調整はしない。
- 新規検査局34480〜35479の1,000局を[生成器](../../../saku/tools/games.cpp)の朔1.0ビルドで作る。序盤後2,170節点、乱数種784766＋局番号、標準の序盤条件。無効値32000を除き、学習用2万件・前調査と初回の456件・Aの400件・Bの検査内で同一または左右反転の局面を重複させない。全局を更新から除外する。
- 深い版と浅い版の整数係数を、検査局の勝敗に対する全対象局面の平均交差エントロピーで比較する。得点は勝ち1、引き分け0.5、負け0。予測は評価値を1,110で割った値のシグモイド。深い版の損失が浅い版より厳密に小さい場合だけ深い版を開発対局候補に残す。差がなければ終了。元の朔との損失差も併記し、棋力は対局でのみ判定する。

## 検査用棋譜と入力の再現

リポジトリ直下から実行する。検査用棋譜を更新しないよう、学習器へ渡す時点で局番号を10倍し、すべて末尾0にする。使用しない着手は `/32000` として履歴だけ残す。検査専用1,000局の106,434手から元の無効値と重複317件を除いた77,897局面で比較する。

```sh
ev=research/2026-12-31/evaluation
work=$(mktemp -d)
git archive a1d32fd saku | tar -x -C "$work"
make -C "$work/saku" build/games build/fit
"$work/saku/build/games" 34480 1000 2170 8 > "$work/games"
gzip -dc "$ev/games.txt.gz" | cmp - "$work/games"
python3 -B saku/tests/samples.py check < "$work/games"
python3 -B "$ev/test_dataset.py"
python3 -B "$ev/dataset.py" "$work"
(cd "$work" && shasum -a 256 shallow deep valid)
```

学習器に渡すファイルのSHA-256は以下のとおり。

```text
9d8d5d54dc7f94f7d2e59f06f184ab7f7fc3ca86e0e9f3a884a8e92484b77e0d  shallow
deaf68477ec41e745e684d7f408d48941e3c80b61bde914b40795a22ba3ce2c2  deep
42a3962da24a8465ed77a5a926480b309b0dc00af22755b1ef22c83abd36f22d  valid
```

## 判定と再学習

**開発対局には深い版Bを1本だけ残す。** 事前条件の「浅い版よりも小さい」を満たした。一方、元の朔1.0より0.000170大きく、予測誤差から棋力向上は確認できない。探索の手順や候補順は元のまま、学習した整数係数だけを差し替える。

| 係数 | 全体 | 先手 | 後手 | 40手未満 | 40〜89手 | 90手以降 |
|---|---:|---:|---:|---:|---:|---:|
| 朔1.0 | 0.5164986 | 0.5161716 | 0.5168280 | 0.5832854 | 0.5062834 | 0.4573021 |
| [浅い版](shallow.inc) | 0.5171351 | 0.5166987 | 0.5175749 | 0.5847374 | 0.5068300 | 0.4571409 |
| [深い版](deep.inc) | 0.5166684 | 0.5163080 | 0.5170316 | 0.5838044 | 0.5062478 | 0.4574902 |

[初期化の差分](fit.patch)は作業先のみに適用する。[学習中の浅い版](shallow.log)・[深い版](deep.log)は0が更新前、1〜4が各周、−1が最終整数係数。[元の学習器での再検査](check.log)は0が係数ゼロ、−1から順に朔1.0、浅い版、深い版。上の手順で生成した入力を使う。

```sh
sh "$ev/build.sh" "$work"
for name in shallow deep; do
  cat "$work/$name" "$work/valid" | "$work/fit" 4 .79 0 .40 > "$work/$name.inc" 2> "$work/$name.log"
  cmp "$work/$name.inc" "$ev/$name.inc"
  cmp "$work/$name.log" "$ev/$name.log"
done
"$work/saku/build/fit" 0 0 0 "$work/saku/src/patterns.inc" "$work/shallow.inc" "$work/deep.inc" < "$work/valid" 2> "$work/check.log"
cmp "$work/check.log" "$ev/check.log"
sh "$ev/candidate.sh" "$work/trial"
shasum -a 256 "$work/trial/Saku-B"
```

試作名は `Saku experiment B`。今回の実行ファイルのSHA-256は `aa9410474036934e10d1e77f7eba3eb2cbd5cec603a423a3d40818d83503d581`。第4回時点で正式版の判定はしていない。
