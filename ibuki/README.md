# 伊吹（Ibuki）1.0

2026年12月28日にC++20で開発した、探索1スレッドのUSI将棋エンジン。盤面処理、探索、定跡、学習器を新しく実装した。自作定跡132局面と、伊吹自身の24,000局を使って学習した係数を実行ファイルに収録している。通常対局中も、同じ歩形や玉位置で静的評価と探索結果がどれだけずれたかを蓄積する。

[設計](DESIGN.md) ・ [対局結果](results/README.md) ・ [調整実験](results/TRIALS.md) ・ [学習手順](tools/README.md) ・ [引き継ぎ](HANDOFF.md)

## 起動とビルド

このMacでは `ibuki/Ibuki` をShogiHome等のUSIエンジン追加画面で選択する。配布用の `ibuki/build/Ibuki-1.0-macOS-arm64.zip` を展開した場合も実行ファイルは1個。macOSのApple Silicon用。システムのlibc++とlibSystemを使用し、モデルや定跡の別ファイルは不要。アドホック署名で、Developer ID署名と公証は行っていない。入手経路が不明なファイルは使わず、必要に応じてソースからビルドする。

リポジトリ直下で実行する。コンパイラとmakeが必要。テストではPython 3の標準ライブラリ、同梱の独立審判やUSIクライアントを利用する。

```sh
make -C ibuki -j4
make -C ibuki test
./ibuki/Ibuki
```

左端のコマンドを標準入力で1行ずつ送る。

| コマンド | 用途 |
|---|---|
| `usi` | 識別情報、設定一覧と `usiok` を確認 |
| `setoption name USI_Hash value 64` | 置換表1～512 MiB、既定64。2の累乗へ切り下げ |
| `setoption name UseBook value false` | 通常対局の定跡を無効化。既定は有効 |
| `setoption name USI_Ponder value true` | 通常探索で読み筋の2手目があれば予想応手を通知。既定は無効 |
| `setoption name MoveOverhead value 100` | 通信余裕1～5,000ミリ秒、既定52。比較対局は双方100 |
| `isready`、`usinewgame` | 初期化、対局状態の更新 |
| `position startpos moves 7g7f 3c3d` | 平手から棋譜を再生。SFENからは `position sfen … moves …` |
| `go btime 60000 wtime 60000 byoyomi 1000` | 残高・秒読みをミリ秒で指定。加算は `binc` と `winc` |
| `go movetime 1000` | 1手の上限をミリ秒で指定 |
| `go nodes 400000`、`go depth 8 searchmoves 2g2f 8h2b+` | 検討時は定跡を使わない。候補一覧は最後に置く |
| `go infinite`、`stop` | 停止を待って1度だけ回答 |
| `go ponder movetime 500`、`ponderhit` | 予測的中の通知から計時 |
| `go mate 1500`、`go mate infinite` | 王手の連続で詰みを証明する。節点と深さの上限は残る |
| `gameover win`、`quit` | 終局と終了 |

`position` は全着手を照合し、不正な手を検出すると以前の局面を保つ。千日手の判定には履歴も送る。通常の探索で表示する詰み予測には選択的な読みが入る。詰将棋には `go mate` を使う。攻方の玉は省略可能。証明した場合は `checkmate` に代表手順が続く。証明できず探索を打ち切ると `timeout`、不詰を確認できた場合は `nomate` を返す。

## 追加検証

`ibuki` ディレクトリで実行する。ベンチマークや時計試験は高負荷の処理と同時に走らせると数値が変動する。

```sh
make -j4 test build/bench
build/rules deep
python3 tests/bench.py 400000 build/bench
ENGINE=./Ibuki python3 ../hayate/tests/clocks.py
ENGINE=./Ibuki python3 ../akatsuki/tests/load.py
ENGINE=./Ibuki python3 ../akatsuki/tests/finish.py
python3 ../minamo/tests/endgames.py ./Ibuki --ms 150
python3 tests/defense.py ./Ibuki
python3 tests/arena.py audit results/*.jsonl
python3 tests/arena.py compare results/final-*.jsonl
zip -j build/Ibuki-1.0-macOS-arm64.zip Ibuki
```

実行ファイル、ZIP、生成した棋譜の原本はGitの管理外。比較棋譜、学習後の係数と再生成手順はリポジトリに収録している。
