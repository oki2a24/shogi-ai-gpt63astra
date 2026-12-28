# 凪（Nagi）1.0

2026年12月29日開発。C++20で書いた単一探索スレッドのUSI将棋エンジン。自己対局で調整した評価係数と自作定跡124局面を実行ファイルに内蔵した。起動時に学習用の棋譜やネットワークは必要ない。

[設計](DESIGN.md) ・ [検証結果と棋譜](results/README.md) ・ [自己対局と学習](tools/README.md) ・ [プロジェクトの順位表](../README.md)

## ShogiHomeなどで使う

Apple Silicon搭載Macでは `nagi/Nagi` または `nagi/build/Nagi-1.0-macOS-arm64.zip` を展開した Nagi をエンジン追加画面で指定する。USIでの表示名は Nagi 1.0。配布用ZIPの中身は実行ファイル1個。アドホック署名で、公証や別のMacでの起動、GUI自体の操作は未検証。バイナリとZIPはGit管理外。

| 設定 | 初期値 | 動作 |
|---|---|---|
| USI_Hash | 64 | 置換表のMiB。1～512の範囲を下側の2の累乗にそろえる。履歴表などは別途確保する |
| MoveOverhead | 55 | 通信・OS待ちの余裕（ミリ秒）。比較対局は双方100 |
| UseBook | true | 通常の時間指定で36手目までの局面が定跡にあれば使う |
| USI_Ponder | false | 読み筋に応手があるときに予想手を出力する |

## ビルドとテスト

ルートで `make -j4`、`make test`。凪だけなら次のとおり。テストにPython 3標準ライブラリとリポジトリに同梱の独立審判・USIクライアントを使う。配布物の作成にはmacOSの codesign、zip、unzip を使う。

```sh
cd nagi
make -j4
make test
build/rules deep
make dist
```

## USIで調べる

起動後に1行ずつ送り、usiok と readyok を待つ。局面を指定し、思考終了後の bestmove を受け取ってから次の操作へ進む。

```text
usi
setoption name USI_Hash value 64
isready
usinewgame
position startpos moves 7g7f 8c8d
go nodes 400000
```

- `position sfen` も受理する。局面の読取りエラーは `info string invalid position` を返して直前の局面を維持する。千日手の判定には手順を含める必要がある。過去に到達可能な局面かどうかまでは判定しない。
- `go movetime 300` は1手の上限を指定する。通常の秒読み、加算、切れ負けではGUIから残り時間を受け取る。入玉宣言時は `bestmove win`、合法手なしでは `bestmove resign`。
- `go depth 8 searchmoves 2g2f 6g6f` で候補を制限できる。`go infinite` は stop、`go ponder` は ponderhit または stop を待つ。終了は quit。
- `go mate 1000` と `go mate infinite` は詰みの専用探索。成功時は checkmate に続けて代表手順を返す。解けない場合は nomate と timeout を区別する。無期限指定でも手数とメモリには上限がある。通常の score mate 表示は通常探索での予測を含む。
