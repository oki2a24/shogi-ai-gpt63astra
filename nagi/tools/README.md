# 凪の自己対局と学習

[生成器](self.cpp) は既存のAI、外部データ、定跡、対外比較の開始手順を使わない。局番号に79073を足した種で最初の11～22手を変える。王手中を除き70%の確率で合法手を3～12手にランダムに絞り、最大620節点で読む。1局ごとに履歴と置換表2 MiBを消去し、200局ごとに局番号順に出力する。1行は局番号、先手の結果（勝1、負−1、他0）、以降の着手とその手番の探索得点。乱択区間、王手中、反復未完了の値32000は学習から除く。宣言、反復、合法手なし、236手か、乱択後に評価差が4600を超えると終了する。優勢側を勝ちとする早期判定は学習用だけに使う。

[学習器](fit.cpp) は対局番号の末尾9を検証に使う。評価値を1050で割ったシグモイドを使う。勝敗と探索値のほかに、先手から見た以後の探索勝率を末尾から指数平滑し、現在とその先の差を反映する。平滑値は現在18%、次の有効局面の平滑値82%。教師は勝敗60%、現在値24%、平滑値16%。12局面単位でシャッフルして最大960局面ごとにAdaGradで更新し、最後の4周を平均、整数化する。ログは周回数、勝敗対数損失、符号と先手・後手それぞれ手番側の勝ち判定が一致した割合。引き分けの目標は0.5で、勝ち判定には含めない。0は基本点、−1は整数表の結果。検証値は候補選定にも使うため独立した棋力の保証にはならない。

## 初回の再現

初期生成器はコミット `a752b83` のソースを別ディレクトリに展開し `make -C nagi build/self` で作る。以下は凪のディレクトリで行い、初期生成器を build/self0 に置く。Apple Silicon Mac の同じC++標準ライブラリを想定。先頭6000局の[検証結果](../results/learn-a.txt)を保存した。

```sh
make build/fit
build/self0 0 16000 2450 9 >build/one
head -6000 build/one | build/fit 11 0.60 >build/a.inc
python3 tests/records.py replay <build/one
```

## 初期生成器16,000局

[全棋譜の合法性](../results/check-one.txt)を独立に確認。全16,000局で13周回した[学習記録](../results/learn-b.txt)と[同一検証集合の比較](../results/valid-b.txt)を保存した。局数と周回数を両方変えたため、予測の改善が片方だけによるとは言えない。build/one のSHA-256は `efb1ddf431b0c6d1eb5790675f86617315f09b3d0019fbc325b18c0e4c55e9eb`。

```sh
build/fit 13 0.60 <build/one >build/b.inc
build/fit 0 0.60 build/a.inc build/b.inc <build/one
```

## 2世代と提出用の整数表

第2世代は c945d3b を別のディレクトリに展開して作った build/self を build/selfA に置く。自己対局は最初の14,000局を使用し、[独立再生](../results/check-second.txt)した。残り4,000局は係数選びに使わない。検証用も含めた3万局のうち、学習は2,081,125局面、検証は228,255局面。2世代目の先頭10,000局を使った途中版も含めて比較する。

```sh
build/selfA 16000 18000 3500 8 >build/two
head -14000 build/two >build/second
tail -4000 build/two >build/unseen
head -10000 build/two >build/part
cat build/one build/part | build/fit 12 0.60 >build/c.inc
cat build/one build/second >build/train
build/fit 15 0.60 <build/train >build/e.inc
build/fit 15 0.78 <build/train >build/f.inc
build/fit 0 0.60 build/a.inc build/b.inc build/c.inc build/e.inc build/f.inc <build/train
cmp src/factors.inc build/f.inc
python3 tests/records.py replay <build/second
```

[途中版](../results/learn-c.txt)、[勝敗比率60%](../results/learn-e.txt)、[勝敗比率78%](../results/learn-f.txt) と[同一検証局面での比較](../results/valid.txt)。整数表の勝敗対数損失は基本点0.5989343、初期6千局0.5604110、1万6千局0.5555498、2世代2万6千局0.5501733、3万局で勝敗60%は0.5487407、勝敗78%は0.5475852。最後の2版だけは教師の混合比以外をそろえた。勝敗78%、現在13.2%、平滑値8.8%を採用した。実戦で2種類の混合比の差を確認したわけではない。

- build/second SHA-256 `dd050c1e42e2ad72a0f67314f705be1b3f0ad9e8d5bb06ddc7003532f9dbea4b`
- build/f.inc SHA-256 `2e3a0ae540eb0a423b70506654382d38fce627b24fa58c6e89617dc435e8f724`

## 係数決定後の確認

第2世代の最後の4,000局（30000～33999番）を一度も学習に使わずに残した。対局番号を一意の末尾9に変換して検証専用にし、先頭から全[429,987手を独立審判で再生](../results/check-unseen.txt)した。[322,312局面での検証](../results/holdout.txt)で整数表の勝敗対数損失は、初期6千局0.5658541、1万6千局0.5600222、2世代2万6千局0.5533408、3万局で勝敗60%が0.5520963、勝敗78%が0.5512846となった。局面の生成元は第2世代と同じで、他の相手への棋力の評価は別途必要となる。

```sh
awk '{$1=$1*10+9;print}' build/unseen | build/fit 0 0.60 build/a.inc build/b.inc build/c.inc build/e.inc build/f.inc
python3 tests/records.py replay <build/unseen
```

build/Nagi-1.0-training.zip は one と second、build/Nagi-1.0-holdout.zip は unseen を収録する。生成を省くときは build 下へ展開し、上記の one と second を直接使う。圧縮日時でZIPのハッシュは変わる。今回のSHA-256は以下のとおり。

| ファイル | SHA-256 |
|---|---|
| unseen | `5ba97e8563bf55423e3e42e0c19cfb2bcfc141721daf5af1cb1fc5f234c073d0` |
| Nagi-1.0-training.zip | `3bbb8605013f3798cfc7571fad36fcefd5850ca1a245647b77f8b0b772f0592e` |
| Nagi-1.0-holdout.zip | `a01eca5e7c087259714e2900170c5c7e50b8308db38f16ca8b977732a4b1522b` |
