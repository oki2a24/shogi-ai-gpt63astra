# 暁だけの自己対局と補正学習

## 教師データ

[生成器](games.cpp) と学習前の探索はコミット `4bda744` に固定する。手数上限は240。局ごとに MT19937 を対局番号＋170311で初期化する。序盤の8～16手は800節点とし、王手を受けていないとき62%の確率で無作為に3～12手に候補を絞る。以降は1手3,600節点。対局番号、先手の結果（勝1、負−1、未決着0）、各着手と先手視点の探索値を出力する。評価の絶対値が4,200以上になると優勢側の勝ちとして生成を止める。この条件は外部との比較対局には使わない。

[学習器](fit.cpp) は棋譜を再生して、序盤の乱択期間と完了深さ0の手（ラベル30000）、王手を受けている局面を除く。番号末尾9の対局は丸ごと検証に回す。過去の比較対局の棋譜、相手の探索値、外部データは使わない。

[特徴](../src/value.cpp) は手番、駒の位置、自玉・敵玉との位置関係、駒への利きと支え、持駒、戦力に応じた玉周辺の制圧、盤全体の利きの広さ。手番側を正、相手側を負とし、手番の定数だけは常に正。基本点に線形補正を足し、1,050で割ってシグモイド関数に通す。教師は同じ変換をした探索値55%と、勝敗を0～1に変換した値45%。未決着は0.5。16局面単位で順序を混ぜ、1,024局面ずつAdaGradで12周する。最後の4周を平均し整数に丸める。検証ログの0は初期値、−1が整数化後。正解率は同点と未決着を0.5で数える。

## 再現

リポジトリ直下から次を実行する。空の一時ディレクトリに生成器を復元するのでGit履歴が必要。macOSのC++標準ライブラリと同じ乱数シャッフルを想定する。データ生成には数分以上かかる。

```sh
work=$(mktemp -d)
git archive 4bda744 akatsuki | tar -xf - -C "$work"
make -C "$work/akatsuki" -j4 build/games
"$work/akatsuki/build/games" 0 10000 3600 7 > "$work/a"
make -C akatsuki -j4 build/fit
akatsuki/build/fit 12 < "$work/a" > "$work/model-a"
shasum -a 256 "$work/a" "$work/model-a"
```

最初の1万局（0～9999）では学習762,338局面、検証82,198局面。勝敗の平均対数損失は0.603364から0.578458、一致率は66.1555%から67.8940%。対局単位で分けても局面同士に相関があり、実戦勝率とは異なる。生成済みのデータから再学習して整数表の一致を確認した。

- 棋譜 a のSHA-256 は `5a9721056ab611d90868aa437b62b3c7b027d7416f63a56bd13ce9e4d284c740`。
- 1万局の係数のSHA-256 は `de2bcecf423bd811cdcfae9889687fd688e430462b58605921db737b2cf3d2f6`。

## 2万局版

同じ初期版で番号10000～19999を追加し、合わせて学習1,520,016局面、検証167,119局面を用いた。この集合で基本評価と補正後を比べると勝敗対数損失は0.612011から0.583446、一致率は66.0314%から67.7191%。[1万局のログ](../results/train-a.txt) と [2万局のログ](../results/train-b.txt) は検証集合が違う。採否の判断には同一開始手順の対疾風戦も使った。

```sh
"$work/akatsuki/build/games" 10000 10000 3600 7 > "$work/b"
cat "$work/a" "$work/b" | akatsuki/build/fit 12 > "$work/model-b"
shasum -a 256 "$work/b" "$work/model-b"
```

- 棋譜 b のSHA-256 は `617f560f490bcc1b7c2fdeeded46fc3d6f84223d8b0459309534ed8ea013cb3a`。
- 2万局の係数のSHA-256 は `e6f27455d109f9f1a9ce0a0657cc3b4af5d7626ddc750807095a4e9a3e3251aa`。

## 世代を変えた追加の5,000局

学習後の評価が選ぶ局面も取り込むため、1万局版の評価と高速化後の探索を使う `c7de848` で自己対局した。番号20000～24999、序盤以外を1手5,000節点とした。定跡を経由せず生成器から探索を呼ぶ。最初の2万局と連結し、学習1,967,135局面、検証216,658局面で同じ手法を適用した。[検証用勝敗の対数損失](../results/train-c.txt) は基本評価0.618201、補正後0.583159。一致率は66.0349%から67.8807%。

```sh
mkdir "$work/next"
git archive c7de848 akatsuki | tar -xf - -C "$work/next"
make -C "$work/next/akatsuki" -j4 build/games
"$work/next/akatsuki/build/games" 20000 5000 5000 4 > "$work/c"
cat "$work/a" "$work/b" "$work/c" | akatsuki/build/fit 12 > "$work/model-c"
shasum -a 256 "$work/c" "$work/model-c"
```

- 棋譜 c のSHA-256 は `4d19c54e312536ebd0a406474087fb187cb82aa65f6dee61e5d2e47632e017a1`。
- 2万5千局の係数のSHA-256 は `97bf23e18d318866efb1772a6e102e8370afdb3df20a625c9fb2ab022ea79766`。

3版とも学習に使わなかった同一の216,658局面で整数係数を比べた。1万局版、2万局版、2万5千局版の順に、勝敗対数損失は0.587740、0.585210、0.583159。一致率は67.5318%、67.6686%、67.8807%。[調整戦](../results/TRIALS.md) と合わせて2万5千局版を採用した。初期版と学習後の生成器をそれぞれGitから復元し、各先頭8局の一致と、保存した全データから再学習した係数の一致を確認した。生成用の大きな中間データはGit管理外。

```sh
cmp "$work/model-c" akatsuki/src/model.inc
```

## 今回保存した棋譜

作業先の `akatsuki/build/Akatsuki-1.0-training.zip`（Git管理外）に全25,000局の棋譜と教師値を保存した。ZIPのSHA-256は `514ab663de86a3fb43b5fadc15715c4b1b121a169f500bcc6f630f617098898f`。生成器のSHA-256は最初の2万局が `c862f2260dfd52699356fb523a9e821a424aedcc48f50fa5f777d29b89dff5a8`、残り5千局が `cf1dd494da20de4fca1033f4ebeb5cf33c8ef1e1a55b01ac0a412269130d5acc`。

`akatsuki/` から以下で再生と係数の照合ができる。[別実装の審判で全2,760,112手を再生した記録](../results/corpus.txt) は着手の合法性と学習用・検証用の局面数の確認であり、探索値の正解性を判定するものではない。

```sh
python3 tests/corpus.py
make -j4 build/fit
unzip -p build/Akatsuki-1.0-training.zip games-a games-b games-c | build/fit 12 > build/replayed.inc
cmp src/model.inc build/replayed.inc
```
