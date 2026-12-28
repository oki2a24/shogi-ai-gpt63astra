# 暁（Akatsuki）1.0

2026年12月28日に開発した、通常探索1スレッドのUSI将棋エンジンです。C++20で盤面、指し手生成、探索、詰み、定跡、評価と学習を実装しました。自作定跡206局面と、暁自身の25,000局から求めた整数の係数を実行ファイルに含みます。

[設計と実装](DESIGN.md) ・ [提出版の対局と検証](results/README.md) ・ [調整戦](results/TRIALS.md) ・ [学習の再現手順](tools/README.md)

## ShogiHomeなどで対局する

1. このMacでは `akatsuki/Akatsuki` を直接選べます。配布用の `akatsuki/build/Akatsuki-1.0-macOS-arm64.zip` を使う場合は、先に展開して実行ファイルを保存します。
2. USIエンジンの追加画面で `Akatsuki` を指定し、表示名 `Akatsuki 1.0` を確認します。ほかの3本は別のエンジンとして登録できます。
3. 対局か検討を選びます。千日手の判定には、可能な限り開始局面からの着手履歴も送ってください。

この実行ファイルはApple Silicon、macOS 27.3で作成しました。リンク先はOSの標準ライブラリです。Developer IDでの署名と公証は行っていません。Git管理外のため、ソースから入手した場合は下記の手順でビルドしてください。

| 設定 | 初期値 | 内容 |
|---|---:|---|
| USI_Hash | 64 | 置換表の上限MiB。1～1024のうち指定以下の2の累乗。静的評価用の表や着手履歴、詰み用領域は別に使用 |
| USI_Ponder | false | 有効で読み筋に2手目があるときだけ通常応答に予想手を付ける |
| UseBook | true | 通常の時間制対局で局面に合う内蔵定跡を使う |
| MoveOverhead | 100 | 通信とOSの実行待ちに見込むミリ秒数。0～5000。短時間では自動で縮める |

## ビルドと起動

C++20コンパイラとmakeを使います。テストにはPython 3の標準ライブラリと同じリポジトリの独立審判・USIクライアントを使います。次は `akatsuki/` で実行します。

```sh
make -j4
make test
./Akatsuki
```

標準入力で試す例です。最初に `usiok`、次に `readyok` を待ち、`go` の後は `bestmove` を待って次の指示を送ります。

```text
usi
isready
usinewgame
position startpos moves 7g7f 3c3d
go depth 8
```

- `position sfen` と `moves` にも対応します。記法や枚数、棋譜の途中に誤りがあれば `info string invalid position` を返し、前の局面を保ちます。SFENからの過去の到達可能性は判定しません。
- `go movetime 300`、`go btime 30000 wtime 30000 byoyomi 1000`、`binc` と `winc`、切れ負け、`go nodes`、`searchmoves` が使えます。指定候補の中に合法手がなければ `bestmove resign` を返します。
- `go infinite` は `stop` で指し手を返します。`go ponder` は `ponderhit` で時計を開始します。停止・局面変更・終了時には探索スレッドを回収します。
- `go mate 1000` と `go mate infinite` は最長63手の連続王手を調べます。詰むときは `checkmate` と代表手順、逃れを確定した場合は `nomate`、制限で未解決の場合は `timeout` を `checkmate` に続けて返します。最短手数は保証しません。
- `gameover` で思考を終了し、`quit` でプロセスを終了します。

## 追加検証と配布

```sh
make -j4 build/bench-test build/enumerate-test
build/rules-test deep
python3 tests/finish.py
python3 tests/benchmark.py
python3 tests/load.py
ENGINE=./Akatsuki python3 ../hayate/tests/clocks.py
python3 ../minamo/tests/endgames.py ./Akatsuki --ms 150
python3 ../minamo/tests/audit.py results/*.jsonl
python3 tests/compare.py results/final-*.jsonl
```

今回のMac用のZIPを作る場合は、空の出力先に対し次を実行します。別のOSやCPU向けには対象環境でビルドして名称も変更してください。

```sh
zip -X -q build/Akatsuki-1.0-macOS-arm64.zip Akatsuki
unzip -t build/Akatsuki-1.0-macOS-arm64.zip
```
