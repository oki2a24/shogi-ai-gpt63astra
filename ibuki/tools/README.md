# 伊吹の教師生成と学習

自己対局の手順と評価値は伊吹だけから生成した。比較相手、評価専用開始手順、外部棋譜は使わない。標準ライブラリと同じ環境での再現を想定する。

## 棋譜

[生成器](generate.cpp) は対局番号に68197を加えた値を種とするmt19937を使う。序盤10～20手は650節点。王手でないとき71%の確率で合法手をシャッフルし3～12手に絞る。以後は既定の節点数を使い定跡なしで反復深化する。1局ごとに履歴と置換表2 MiBを初期化し、200局ごとに番号順に出力する。

1行は対局番号、先手の結果（勝ち1、負け−1、その他0）、以後は着手とその直前の手番側評価をコロンで区切った組。評価絶対値4,300以上の優勢側を勝ちとし、合法手なし、宣言、反復でも止める。240手で打ち切り。序盤乱択期間・王手中・反復未完了は値32000として学習から除く。この早期決着は教師生成限定。

| ファイル | 生成版 | 対局番号 | 乱択終了後 | 実行時の並列数 | 独立再生 |
|---|---|---|---|---|---|
| first | `de0ccaa` | 0～15999 | 3,200節点 | 8 | [2,047,901着手](../results/replay-first.txt) |
| later | `7fe0006` | 16000～23999 | 3,650節点 | 6 | [1,091,542着手](../results/replay-later.txt) |

2本目は12,000局分の生成を開始し、提出用に先頭8,000局を固定した。2本目の生成器の評価は1本目の先頭7,400局で学習した。教師値が正しいかは独立再生では検証できない。

## 学習の契約

[学習器](fit.cpp) は [特徴抽出](../src/eval.cpp) の整数番号を手番側が正、相手側が負として蓄積し、基本評価に加える。確率は評価値を1,050で割ったシグモイド関数。目標は勝敗56%（未決着は0.5）と浅い探索値の確率44%。対局番号末尾9を検証専用とする。16局面ごとのブロックを混ぜ、1,024局面ずつAdaGradで12周する。最後の4周の平均を整数化する。ログ中の0は基本点、−1は整数化後。

[同一の検証集合](../results/validation.txt) で勝敗対数損失は7,400局版0.614787、14,000局版0.612242、24,000局版0.608567。小さい方が良い。最終版は[学習2,225,041局面、検証248,679局面](../results/fit-24000.txt)。同じ対局内の局面には相関があり、また検証値も採用判断に使ったため、対外棋力は別の開始局面を用いた実戦で測る。[平滑化の比較](../results/interim.txt) は初期版12,000局と次世代2,000局だけの検証集合。

## 再現

リポジトリ直下で実行する。現行版で教師を作り直すと異なる棋譜になるので過去コミットを使う。ZIPがある場合は生成を省き、展開した first と later を使ってもよい。

```sh
d=$(mktemp -d)
mkdir "$d/a" "$d/b"
git archive de0ccaa ibuki | tar -xf - -C "$d/a"
git archive 7fe0006 ibuki | tar -xf - -C "$d/b"
make -C "$d/a/ibuki" -j4 build/generate
make -C "$d/b/ibuki" -j4 build/generate
"$d/a/ibuki/build/generate" 0 16000 3200 8 > "$d/first"
"$d/b/ibuki/build/generate" 16000 8000 3650 6 > "$d/later"
make -C ibuki -j4 build/fit build/validation
head -7400 "$d/first" | ibuki/build/fit 12 > "$d/w1"
cmp "$d/w1" "$d/b/ibuki/src/weights.inc"
(head -12000 "$d/first"; head -2000 "$d/later") | ibuki/build/fit 12 > "$d/mid"
cat "$d/first" "$d/later" | ibuki/build/fit 12 0.56 > "$d/submitted"
cmp "$d/submitted" ibuki/src/weights.inc
cat "$d/first" "$d/later" | ibuki/build/validation "$d/w1" "$d/mid" "$d/submitted"
cat "$d/first" "$d/later" | python3 ibuki/tests/generate.py all
```

## SHA-256

- 生成器1 `b2a5093e7d6657cbfbebff1ce97930ba0a50e7afd24ce045d944c2101d8756b7`
- 生成器2 `0c8f5000484143e0d29213e5e8efee5d31d01e856b6c6dabf2375fa1edf5aca9`
- first `7b8a79ccdbf72fb59af7e3ea082fb7acab2a04ad957f7867c85c6e518e96ada9`
- later `36b0b50a0282316fa06ccd9e19765e7153206c25fe95f06af4eac2bbb405daa4`
- 提出係数 `2a3bf02ea0d811ef329456b4184fe30b5a0c65b22c83c39be238fc5114be295c`
- `ibuki/build/Ibuki-1.0-training.zip`（Git対象外） `cd42c05cc1513b84552654f1861b3317642d387972caf5bdfecf332d26104d00`

## 係数を固定した後の追加検証

第二世代の生成は番号27999まで続いた。番号24000～27999の4,000局を学習と採用判断に含めず別に保存した。学習と同じ探索器で作った標本なので、相手の違いに対する検証ではない。[独立審判で545,003手を再生](../results/replay-holdout.txt)した。各行の先頭の番号だけを一意な末尾9の番号に読み替え、4,000局全てを[検証器](validation.cpp)に渡した。[結果](../results/holdout.txt) は評価対象431,009局面で勝敗対数損失が順に0.626531、0.624594、0.620764。

- `ibuki/build/Ibuki-1.0-holdout.zip` のSHA-256は `48babe6a5ea79100febad756a10e8ea80c216411ffcc6022870c1d89656ef7dd`。
- 展開した holdout のSHA-256は `6851156782bc91914a70033c52460c5bd5fece1b7c7e9140ee4222df15794764`。

上記の再現手順の続きとして実行できる。

```sh
"$d/b/ibuki/build/generate" 24000 4000 3650 6 > "$d/holdout"
python3 ibuki/tests/generate.py all < "$d/holdout"
awk '{$1=$1*10+9; print}' "$d/holdout" | ibuki/build/validation "$d/w1" "$d/mid" "$d/submitted"
```
