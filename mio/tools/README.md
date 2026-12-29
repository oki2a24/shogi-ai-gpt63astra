# 澪だけの自己対局と係数の再現

既存の対局相手、評価表、定跡、過去の棋譜は教師に使わない。[生成器](generate.cpp) が平手から毎回新しく指す。既存の独立審判は生成後の検査にのみ使う。

## データの作り方

局番号に392714を足して MT19937 の種とする。序盤10～24手は王手中を除き70%の確率で4～13個の合法手に絞り、最大400節点。以後は第1世代で1,850節点、第2世代で1,950節点。置換表1 MiBと履歴を各局リセット。詰み専用探索と定跡は使わない。宣言、反復、合法手なし、224手のいずれかで停止する。乱択後に絶対値4,600超の評価が得られれば優勢側を勝者として記録する。この早期決着は自己対局に限る。224手の未決着は引き分け扱い。

1行は局番号、先手勝ち1・後手勝ち−1・引き分け0、その後は「USIの手:直前の手番側探索値」。序盤乱択、王手中、反復未完了は32000とし、局面更新だけに用いる。教師を200局単位で局番号順に出力する。スレッド数によらないことは[再現テスト](../tests/generator.py)で検査した。標準ライブラリの乱択実装が異なる環境では完全一致しない可能性がある。

## 学習

[学習器](fit.cpp) は自作の基本点に特徴量の和を加え、1,050で割ってシグモイド関数で勝率に変える。検証用に局番号末尾9を取り分ける。現在の探索勝率と、先手視点でその後の有効局面を末尾から現在16%・将来84%で平滑化した勝率を57対43で混ぜ、手番視点に直して勝敗の教師と合わせる。最後の有効局面では将来値を勝敗で初期化する。12局面単位でシャッフルし、最大768局面ごとにAdaGradで更新する。最後の4周の平均を整数化する。評価尺度は実際の勝敗に対する平均対数損失。小さいほどよい。

| 版 | 使用局数（検証含む） | 周回 | 勝敗の比率 | 共通検証 | 事後検証 |
|---|---:|---:|---:|---:|---:|
| 基本点 | 0 | 0 | — | 0.5996939 | 0.5867230 |
| [A](../results/fit-a.txt) | 2,400 | 12 | 78% | 0.5795776 | 0.5626242 |
| [B](../results/fit-b.txt) | 5,400 | 11 | 76% | 0.5704697 | 0.5591007 |
| [C](../results/fit-c.txt) | 14,000 | 14 | 78% | 0.5667860 | 0.5515218 |
| [D 提出版](../results/fit-d.txt) | 20,000 | 15 | 79% | 0.5638610 | 0.5478266 |

- [共通検証](../results/check-models.txt) は全2万局のうち末尾9の153,390局面。学習は残り1,371,721局面。第2世代を生成したBも末尾9の局面を勾配計算に使わない。
- [事後検証](../results/holdout.txt) はDの固定後に別の2,000局の159,493局面を採点した。各結果の0は基本点、−1～−4はA～D。生成元は第2世代と共通であり、他エンジンへの棋力を直接測るものではない。
- [第1世代](../results/replay-first.txt)と[第2世代](../results/replay-second.txt)の全着手を独立審判で再生した。[分割テスト](../tests/fit.py)で検証用の勝敗を変えても係数が変化しないことを確認した。

## 再現手順

Apple Silicon、Apple clang、C++20。最初はリポジトリ直下。生成時と同じコミットを一時領域に展開する。既存の作業ツリーは切り替えない。保存した mio/build/Mio-1.0-training.zip を使う場合、生成と切り分けを省き、mio/build に first、later、unseen を展開してよい。

```sh
tmp=$(mktemp -d)
mkdir "$tmp/first" "$tmp/second"
git archive e230a18 mio | tar -xf - -C "$tmp/first"
git archive a7e4b7c mio | tar -xf - -C "$tmp/second"
make -C "$tmp/first/mio" build/generate
make -C "$tmp/second/mio" build/generate
cd mio
make build/fit
"$tmp/first/mio/build/generate" 0 14000 1850 9 > build/first
"$tmp/second/mio/build/generate" 14000 8000 1950 9 > build/second
head -6000 build/second > build/later
tail -2000 build/second > build/unseen
python3 tests/generator.py replay < build/first
cat build/later build/unseen | python3 tests/generator.py replay
```

以後は mio ディレクトリで実行する。事後検証は局番号だけを変えて全局を検証用にする。

```sh
cat build/first build/later > build/train
head -2400 build/first | build/fit 12 0.78 > build/a.inc
head -5400 build/first | build/fit 11 0.76 > build/b.inc
build/fit 14 0.78 < build/first > build/c.inc
build/fit 15 0.79 < build/train > build/d.inc
cmp build/d.inc src/data.inc
build/fit 0 0 build/a.inc build/b.inc build/c.inc build/d.inc < build/train
awk '{$1=10*$1+9;print}' build/unseen | build/fit 0 0 build/a.inc build/b.inc build/c.inc build/d.inc
```

| 対象 | SHA-256 |
|---|---|
| first | `a4432117caf996a7073d8783c0e3a69194902233121de8253d79510ec27db69c` |
| later | `e30002d3de594a650f6714ebf75a2b04767f052aadd3b5da5d47c5a956dc34e1` |
| unseen | `8f4888e1c718cff918b92dd0179bf17f8115dc73aa37834595f05f0b93836559` |
| src/data.inc | `7ac916bdd3c75b5b1a459316124a5ec09052dcf8ff1225a77a308fa0156e3388` |
| Mio-1.0-training.zip | `2e4483cc398ac45ff1961a7f7fc5cd28baa41be19f478f454655ded263090dec` |
