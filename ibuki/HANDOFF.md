# 伊吹 1.0 から次のサイクルへ

作業日は2026年12月28日。作業先は `/Users/oki2a24/shogi-ai-gpt63astra`、開始時のHEADは `02a64f7`。提出版は `cc5a61d`、5本の統合は `0fe4261`。実装の依存先は標準ライブラリのみ。次回は [ルートの直接対局表](../README.md) と各提出版の棋譜を読み直してから比較対象を決める。

## 再開の手順

```sh
cd /Users/oki2a24/shogi-ai-gpt63astra
git status -sb
git log -10 --oneline
make -j4
make test
cd ibuki
make -j4 build/bench build/enumerate-test
build/rules deep
python3 tests/arena.py verify
python3 tests/arena.py audit results/*.jsonl
python3 tests/arena.py compare results/final-*.jsonl
python3 tests/defense.py ./Ibuki
python3 tests/bench.py 400000 build/bench
ENGINE=./Ibuki python3 ../hayate/tests/clocks.py
ENGINE=./Ibuki python3 ../akatsuki/tests/load.py
```

[利用方法](README.md) ・ [設計](DESIGN.md) ・ [試作戦](results/TRIALS.md) ・ [提出版と対局の再現](results/README.md) ・ [学習の再現](tools/README.md) を参照。実行ファイルは `ibuki/Ibuki`。配布用、学習用、事後検証用ZIPは `ibuki/build/` にありGit管理外。クローンで取り直す場合は生成器を履歴から復元すること。

## 判断を次へ渡す

- 14,000局の係数で、駒打ち詰みの確認を加えると深さ1の見落としを解消した。24局では勝ち越さなかった。移動する駒による一手詰みと、離れた大駒打ちまで拡張したときの時間当たりの発見率を測りたい。
- 対局中の誤差補正・王手回避の短縮量修正・パス後の応手順位修正を合わせた版が20勝11敗1千日手。補正表単独の効果を測るには、短縮量と優先順位の修正を維持したまま、補正の読取りだけを0にした版と比較する。王手駒の集合値を整数の短縮量から引かない。
- 利きの個数の係数に隣接平均をかけた版は勝敗対数損失と対局の双方で悪化した。全域を一律に平滑化する案は優先度が低い。提出版は初期16,000局と学習済みの伊吹8,000局を併用した。代替案は同じ世代構成での勝敗ラベルの比率と、異なる世代構成で同じ比率の比較を分ける。
- 新規の開始番号48～75は今回の対外評価専用。次回これを調整に使う場合はさらに別の局面を先に固定する。[比較用スクリプト](tests/arena.py) は既存の審判へ新しい手順を渡す。定跡ありの試験は序盤を含めて指させる。
- 暁の敗戦31は117手目の段階で実戦手と他候補がともに大幅な劣勢、43は178手目の通常探索で詰み予測だった。守りの選択肢を探すならさらに手前から戻る。実戦手と代替手を同じ節点数で読み、相手の反撃は全応手の証明でも確認する。
- 8局並行では通信余裕100ミリ秒でも双方に時間切れが出た。過大な並行数を避け、時間切れが出た組を先後とも再試験する。時間切れを消して元の記録を上書きしない。
