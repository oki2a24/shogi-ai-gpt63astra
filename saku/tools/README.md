# 朔の評価学習

朔の [生成器](games.cpp) と [学習器](fit.cpp) は C++20。既存のエンジンの出力や定跡を教師には使わない。初期の駒価値・利き・位置の基本点は [value.hpp](../src/value.hpp) で定義した。

## 棋譜を作る

- 1局ごとに1 MiBの置換表と履歴を初期化。局番号に784766を足したものを MT19937 の種とする。対局は1スレッド、10局並列。200局ずつ番号順に書く。スレッド数を変えても同じ出力になるか [小標本で検査](../tests/samples.py) している。
- 平手から10〜25手は490節点。王手中を除き、局番号を4で割った余りが2のとき48%、それ以外は76%の確率で合法手を混ぜ、先頭5〜17手の範囲で候補を制限する。ランダムな候補だけで序盤の分布を決めず、通常の全候補探索に近い局も含める意図がある。
- その後は第1世代が1手1,780節点、第2世代が2,170節点、両方深さ20が上限。入玉、合法手なし、反復または序盤後に探索値の絶対値が5,600を超えたら終了。通常の千日手と236手上限は0とする。大差による打ち切りは真の勝敗と異なることがある。
- 行の先頭は局番号と先手から見た勝敗（1、0、-1）。以降は着手とその直前の手番側の評価を / で区切る。32000 は序盤・王手中・反復未完了のため更新対象から除く記号。大差判定をした時点の候補は指していない。
- [第1世代](../results/check1.txt) 18,000局（0〜17999）で1,892,429手、[第2世代](../results/check2.txt) 16,000局（18000〜33999）で1,693,104手を独立審判で再生。計34,000局、3,585,533手の着手を検査した。勝敗の早期判定の精度は未検証。

## 学習と検査の分離

局番号末尾0は更新しない。第1世代先頭10,000局で得た係数 A を使って第2世代を生成する。両世代先頭から計32,000局を使い、28,800局・2,225,458局面で更新、3,200局・249,041局面で検証した。最後の2,000局・153,708局面は D と E の選定後の別検査に残した。同じ局面が別の棋譜に出ることはある。

探索値を1,110で割ってシグモイドに通す。後続予測は終局結果から逆にたどり、各有効局面で先手側確率にそろえて19.5%ずつ更新する。D の教師は手番側の勝敗（引き分け0.5）79%と、現在の確率52%・後続予測48%の混合を21%。E では勝敗比率を24手目まで40%とし、78手目まで直線的に79%へ戻す。手数は0始まり。

6局面ずつを乱数種910055で並べ替える。最大960局面を単位に交差エントロピーの誤差で AdaGrad 更新を行う。二乗和初期値640、係数の減衰項0.00067、学習率6.5。最後4周の係数を平均して丸め、整数配列として実行ファイルに含める。学習ログの行頭は0が基本点、正数が周回、-1が整数化後。検査モードの負数は指定したファイル順。

## 再現手順

macOS 27.3 arm64、Apple clang 21、libc++ で測定。標準ライブラリの違いによって乱数の並べ替えなどが変わることがある。以下は saku ディレクトリで実行する。生成用の2版は履歴から別領域に展開し、作業中の本体は書き換えない。

```sh
mkdir -p build/seed build/wave
git -C .. archive 6a33d9b saku | tar -x -C build/seed
git -C .. archive 440a774 saku | tar -x -C build/wave
make -C build/seed/saku build/first
make -C build/wave/saku -j4 build/games build/fit
build/seed/saku/build/first 0 18000 1780 10 >build/g1
head -10000 build/g1 | build/wave/saku/build/fit 13 .78 .50 >build/A.inc
cmp build/A.inc build/wave/saku/src/patterns.inc
build/wave/saku/build/games 18000 16000 2170 10 >build/g2
python3 tests/samples.py check <build/g1
python3 tests/samples.py check <build/g2
```

ローカルの `build/Saku-1.0-training.zip` に g1 と g2 を格納し、[各SHA-256](../results/data.sha) を記録した。手元にあれば別の空の作業先で `unzip build/Saku-1.0-training.zip -d build` として生成を省ける。ZIPはGit管理外。

```sh
make build/fit
head -14000 build/g2 >build/dev2
cat build/g1 build/dev2 >build/allfit
build/fit 15 .79 .48 .79 <build/allfit >build/D.inc
cmp build/D.inc src/patterns.inc
build/fit 15 .79 .48 .40 <build/allfit >build/E.inc
awk '$1%10==0' build/allfit | build/fit 0 0 0 build/D.inc build/E.inc
tail -2000 build/g2 | awk '{$1=$1*10;print}' | build/fit 0 0 0 build/D.inc build/E.inc
```

最後の行では全ての番号を10倍して検査のみに回す。低い損失は実戦の勝ち越しを保証しない。[整数係数の再学習照合](../results/relearn.sha) ・ [候補の比較](../results/TRIALS.md) と [設計](../DESIGN.md) を参照。
