# 澪（Mio）1.0

2026年12月29日にC++20で開発したUSI将棋エンジン。通常探索は1スレッド。自作定跡124局面と2世代の自己対局で調整した係数を内蔵しており、実行時に棋譜やパラメーターのファイルは不要。

[設計](DESIGN.md) ・ [自己対局と学習](tools/README.md) ・ [試作版](results/TRIALS.md) ・ [提出版の成績と棋譜](results/README.md) ・ [引き継ぎ](HANDOFF.md)

## ShogiHomeなどで使う

Apple Silicon搭載Macでは、mio/build/Mio-1.0-macOS-arm64.zip を展開して、中の Mio をUSIエンジン追加画面で選択する。ビルド済みの mio/Mio も選べる。表示名は Mio 1.0。起動後は標準入力でUSIコマンドを待つ。配布ファイルは開発環境上で展開・署名検査・通信試験を行った。別のMacでの実行、GUI画面での操作、Appleの公証は未検証。

| オプション | 既定値 | 意味 |
|---|---:|---|
| USI_Hash | 64 | 置換表のMiB数。1～512、2のべきに切り下げる |
| USI_Ponder | false | 予想応手を付加する |
| UseBook | true | 時計付きの通常対局で内蔵定跡を使う |
| MoveOverhead | 55 | 通信とスケジューリングの余裕、ミリ秒。0～5000 |

短時間で多くの対局を並行すると通信余裕を超過することがある。比較の実測と再測定は[検証記録](results/README.md)を参照。

## 作成と確認

リポジトリ直下から実行する。動作試験にはPython 3の標準ライブラリを使う。dist はmacOS arm64用。バイナリ・ZIP・自己対局原本はGit管理外。

```sh
make -C mio -j4
make -C mio test
make -C mio dist
mio/Mio
```

起動後に次を1行ずつ入力する。go への bestmove を待ってから quit を送る。

```text
usi
isready
usinewgame
position startpos moves 7g7f 3c3d
go movetime 1000
quit
```

- 検討には `go depth 8`、`go nodes 150000`、`go infinite` と `stop` を使える。候補を限定する例は `go depth 6 searchmoves 2g2f 6g6f`。
- 時間指定は btime、wtime、byoyomi、binc、winc に対応。予測読みは `go ponder` に続けて ponderhit または stop。宣言可能な通常対局では win、合法手がなければ resign。
- `position sfen 7lk/7p1/7S1/9/9/9/9/9/K8 b GP 1` の後で `go mate 1000` を送ると詰みの代表手順を返す。詰みが見つからない場合は不詰 nomate と制限到達 timeout を区別する。専用探索にも手数・節点の上限がある。
