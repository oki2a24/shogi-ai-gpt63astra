# 鴇の自己対局と評価学習

2026年12月30日、Apple Silicon、Apple clang 21、C++20。外部の棋譜・教師・定跡は使わず、[生成器](self.cpp)と[学習器](fit.cpp)を作った。既存の棋譜は対戦と検査に限って使った。

## 自己対局

- 1局ごとに履歴と1 MiBの置換表を初期化。平手から手番ごとに同じ探索器を使い、局番号に967313を加えて MT19937 を初期化する。200局ずつまとめ、並列実行後に番号順で保存。[並列度を変える検査](../tests/corpus.py)を用意した。
- 初めの10〜26手は360節点。王手中を除き、局番号が4の倍数なら40%、それ以外なら75%の確率で、交換評価が−110以上の合法手を着手後の評価で並べ、上位8〜18手の範囲から選ぶ。後半は第一世代1,370節点、第二世代1,760節点。深さ上限は18。
- 合法手なし、宣言勝ち、連続王手で決着。通常の千日手と232手到達は引き分け扱い。序盤後に評価値の絶対値が5,450を超えたら優勢側の勝ちとする。この早期判定に誤りが含まれる可能性がある。
- 各行は局番号、先手から見た勝敗（1、0、−1）、続いて着手とその直前の手番側得点を `:` で結んだもの。序盤・王手中・反復未完了は32000に置換して学習から除外する。

| 世代 | 局番号 | 局数 | 独立審判で再生した手数 | 並列数 |
|---|---|---:|---:|---:|
| 初期評価 | 0〜13599 | 13,600 | [1,218,870](../results/replay1.txt) | 10 |
| 初回係数A | 13600〜31399 | 17,800 | [1,905,125](../results/replay2.txt) | 9 |

計31,400局、3,123,995手。勝敗の裁定精度は再生試験の対象外。両世代の先頭から合わせて25,600局を使用した。番号末尾0の2,560局・175,672局面で検証し、残る23,040局・1,614,138局面で更新。別の5,800局・459,203局面は最終候補選定後の検査専用。異なる対局が同じ局面を通ることはある。

## 教師と更新

得点を1,060で割ってシグモイドに通す。勝ちを1、引き分けを0.5、負けを0とする。終局結果で後続値を初期化し、有効局面を逆順にたどる。手番側から見た教師は勝敗79%と、現在の探索確率46%・後続値54%の混合を21%。後続値は先手視点にそろえ、現在の探索確率を24%混ぜる。

6局面単位の並びを乱数種981761でシャッフルし、最大960局面ずつ二値交差エントロピーの誤差から AdaGrad 更新する。学習率6.25、二乗和初期値640、減衰係数は隣接特徴0.00125、他0.00065。最後4周の平均を整数に丸める。ログは周回番号、検証全体と42手未満の対数損失、勝ちとそれ以外の分類一致率。0行が基本点、学習時の−1行が整数係数。

## 再現

以下は toki で実行する。現在の探索は生成時から変更されているので、生成器は指定のコミットを別領域に展開する。標準ライブラリとコンパイラの違いで乱数列や浮動小数点の演算が変わる可能性がある。

```sh
mkdir -p build/one build/two
git -C .. archive d05f4ba toki | tar -x -C build/one
git -C .. archive 9e8d9ae toki | tar -x -C build/two
make -C build/one/toki build/self
make -C build/two/toki build/self
make build/fit
build/one/toki/build/self 0 13600 1370 10 >build/g1
head -8000 build/g1 | build/fit 12 .79 1 >build/A.inc
cmp build/A.inc build/two/toki/src/learned.inc
build/two/toki/build/self 13600 17800 1760 9 >build/g2
python3 tests/corpus.py check <build/g1
python3 tests/corpus.py check <build/g2
```

保存済みの `build/Toki-1.0-training.zip` を使う場合は空の build に `unzip build/Toki-1.0-training.zip -d build` で2ファイルを展開し、[識別値](../results/data.sha)を確認する。ZIPと実行ファイルはGit管理外。生成を省いても次の手順で提出係数が得られる。

```sh
make build/fit
head -12000 build/g2 | cat build/g1 - >build/medium
build/fit 14 .79 1 <build/medium >build/selected.inc
cmp build/selected.inc src/learned.inc
tail -5800 build/g2 | awk '{$1=$1*10;print}' | build/fit 0 .79 1 build/selected.inc
```

最後のコマンドでは末尾を0にそろえて全局を検査に回す。[ZIPから再学習した照合結果](../results/retrain.sha)と[短縮版・特徴の比較](../results/TRIALS.md)を参照。
