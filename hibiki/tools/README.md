# 響の自己対局と評価学習

[生成器](self.cc) と [学習器](train.cc) は C++20。初期値は響の手製評価で、外部の対局、他機種の評価値、外部モデルは使わない。以下はリポジトリの `hibiki/` で実行する。原データはローカルの `build/Hibiki-1.0-training.zip` に収録した。Git 管理対象は生成器、係数、生成条件と検証記録。ZIP がなくても第1世代から再生成できる。

## 生成

1. 局番号に 621298 を足して乱数を初期化する。1局ごとに置換表 1 MiB と履歴を初期化し、250局単位で番号順に出力。9スレッドは対局の並列数で、各探索は1スレッド。
2. 平手から最初の10～25手は475節点。非王手時は73%の確率で合法手をシャッフルして4～16候補以内に絞り、局面を分散する。以後は第1世代が1,650節点、第2世代が1,750節点。深さ上限18。入玉、合法手なし、反復、序盤後の探索値の絶対値が5,100を超えたときに終了。232手の上限と通常の千日手は教師上の引き分け。大差での打ち切りには誤判定の余地がある。
3. 各行は局番号、先手から見た結果（1、0、-1）、続いて各着手と着手前の手番側探索値。32000 は序盤、王手中、反復未完了などの学習除外。大差での判定手自体は指さない。学習用の記録は実戦の全棋譜とは用途が異なる。
4. 第1世代は学習部を切った18,000局（0～17999）。先頭10,000局から A を作成し、A で第2世代9,000局（18000～26999）を生成。最後の1,000局（26000～26999）は係数選定後の別検査に残す。

当時の探索実装で両世代を生成する例。作業ツリーの実行ファイルや係数には触れない。元の環境は macOS 27.3 arm64、Apple clang 21、libc++。別の標準ライブラリではシャッフル順などが変わり得る。

```sh
mkdir -p build/generator
git -C .. archive a8d81c3 hibiki | tar -x -C build/generator
make -C build/generator/hibiki -j4 build/seed build/self build/train
gen=build/generator/hibiki/build
"$gen/seed" 0 18000 1650 9 >build/early
head -10000 build/early | "$gen/train" 12 0.76 0.40 >build/a.inc
cmp build/a.inc build/generator/hibiki/src/coeff.inc
"$gen/self" 18000 9000 1750 9 >build/late
python3 tests/corpus.py check <build/early
python3 tests/corpus.py check <build/late
```

[第1世代](../results/replay1.txt) 1,871,571手と [第2世代](../results/replay2.txt) 949,197手を独立実装で再生した。着手の合法性を照合し、評価による早期勝敗の正しさまでは保証しない。[ハッシュ](../results/training-sha256.txt) の先頭2行が各データ。生成順の再現性は [小規模試験](../tests/corpus.py) でも確認する。

## 提出版の再学習

```sh
make build/train
mkdir -p build/replay
unzip -oq build/Hibiki-1.0-training.zip -d build/replay
head -8000 build/replay/late >build/replay/part
cat build/replay/early build/replay/part | build/train 14 0.79 0.40 >build/replay/w.inc
cmp src/coeff.inc build/replay/w.inc
tail -1000 build/replay/late | awk '{$1=$1*10; print}' | build/train 0 0 0 build/replay/w.inc
```

生成し直した場合は展開の行を `cp build/early build/late build/replay/` に置換する。検査専用では全局の番号を10倍して検証側に送る。[配布用データからの再学習結果](../results/fit-check.txt) では整数係数が一致した。

学習局と検証局は局番号末尾で隔離する。末尾0の2,600局を検証に、残り23,400局を更新に使用し、対象局面はそれぞれ198,201、1,793,707。検証局の結果を変えても係数が変わらないことを [検査](../tests/weights.py) する。同一局面が別の対局で出現することはある。

評価値を1,130で割ってシグモイドに通す。教師は手番から見た勝敗を79%、残り21%に現在の探索確率と後続局面の平滑確率を6対4で混ぜる。平滑化は終局結果から逆算し、先手側の確率で新しい観測に17%ずつ寄せる。駒得などの固定部分は更新しない。8局面を一塊にして乱数種40187で並べ替え、最大960局面ごとに AdaGrad で更新。二乗和初期値840、学習率6.8、重み減衰0.00072。最後の4周の平均を整数に丸めて実行ファイルに組み込む。ログの0は固定点、正数は周回、-1は丸め後。検査モードの負数は係数ファイルの指定順。

[候補比較と不採用案](../results/TRIALS.md) ・ [評価の実装](../src/score.h) ・ [設計](../DESIGN.md)
