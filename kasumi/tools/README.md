# 霞の自己対局と係数選択

外部の棋譜、他エンジンの生成物、対朔戦の手順は学習に使用していない。調整対局の勝敗だけを候補選択に使用した。検証局は対局番号が10の倍数。世代の追加ごとに初期点から再学習する。

| 世代 | 対局番号 | 生成時の探索と評価 | 1手の節点上限 | 累積学習局面 | 累積検証局面 | 混合教師への検証損失（初回→最良） |
|---|---|---|---:|---:|---:|---|
| 1 | 0〜11999 | 9697c48、手作業 | 750 | 430656 | 93668 | [0.643157 → 0.583667](../results/fit1.txt) |
| 2 | 12000〜23999 | 同探索、第1世代 | 950 | 843339 | 183630 | [0.688356 → 0.568492](../results/fit2.txt) |
| 3 | 24000〜32799 | 7ccd391、第2世代 | 1650 | 1227534 | 269440 | [0.693449 → 0.559428](../results/fit3.txt) |

[生成器](games.cpp)は平手から対局番号+43019で乱数を初期化し、22手目まで非王手時の約3分の1で合法手を最大5候補へランダムに絞る。探索は最大深さ8。反復を完了できない場合は中断時の根の候補を使う。合法手なし、宣言、反復のほか、38手目以降で絶対値2500超を勝敗として打ち切る。210手上限は引き分け。最後の評価による裁定手も記録するため、棋譜の末尾が詰みとは限らない。1行は対局番号、先手から見た勝敗（1、0、-1）、以降は手の整数と手番から見た点数の繰り返し。[全再生](../results/corpus.txt)は勝敗の妥当性までは検査しない。

[学習器](fit.cpp)は先手から見た点を540で割りシグモイドで確率にする。終局から逆向きに、未来側65%と当該手の探索値35%を混合する。評価0の手は更新しない。この平滑値32%と終局ラベル68%が教師。先頭8手を除外し、学習局は手数の偶奇を対局番号に合わせて半数を使う。検証局は両手番。1024局面ずつ勾配を累積してAdaGradで更新し、検証対数損失の最小時点を整数に丸める。端数の勾配は次周の最初の更新まで残る。各世代の検証集合と教師は異なる。

[共通検査](../results/loss.txt)では全世代の検証3280局・269440局面を使い、終局ラベルのみとの損失を測った。手作業0.744924、第1世代0.606156、第2世代0.581853、第3世代0.577563。候補の選択にも使った検証集合を含み、未使用の独立テストではない。[調整戦](../results/TRIALS.md)により第1世代を採用した。

## 再現手順

macOS arm64 で kasumi に移動し、作業用に空の build を使う。乱数の並べ替えは標準ライブラリにも依存する。対局生成は8並列。過去の探索は作業ツリーを切り替えずに展開する。再生成時に既存の build/data* を上書きするため、原本を保持したい場合は別のチェックアウトを使う。

```sh
mkdir -p build/gen1 build/gen3
git -C .. archive 9697c48 kasumi | tar -x -C build/gen1
git -C .. archive 7ccd391 kasumi | tar -x -C build/gen3
make -C build/gen1/kasumi build/games build/fit
make -C build/gen3/kasumi build/games
cp build/gen1/kasumi/build/games build/games
cp build/gen1/kasumi/build/fit build/fit
sh tools/run.sh 0 1500 750
build/fit 14 <build/data0 >build/first.weights
sh tools/run.sh 12000 1500 950 build/first.weights
cat build/data0 build/data12000 | build/fit 20 >build/second.weights
cp build/gen3/kasumi/build/games build/games
sh tools/run.sh 24000 1100 1650 build/second.weights
cat build/data0 build/data12000 build/data24000 | build/fit 20 >build/third.weights
shasum -a 256 -c results/data.sha
python3 tests/corpus.py
for tag in first second third; do
    python3 tools/embed.py build/$tag.weights | cmp - src/$tag.inc
done
python3 tools/mix.py >build/mix.weights
python3 tools/scale.py src/second.inc >build/scaled.weights
c++ -O3 -std=c++17 tools/loss.cpp -o build/loss
cat build/data0 build/data12000 build/data24000 | build/loss build/{first,second,third,scaled,mix}.weights
```

追加特徴の実験は build/gen3/kasumi/src/eval.hpp に [差分](../results/context.patch) を patch で適用し、同ディレクトリの上位にある学習器を再コンパイルする。第1・2世代を連結した入力で18周。係数を tools/embed.py で整数配列にする。[損失](../results/context.txt)。配布バイナリに組み込む係数は first.inc のみ。生成した生データはGit管理外。[ハッシュ](../results/data.sha)で照合できる。
