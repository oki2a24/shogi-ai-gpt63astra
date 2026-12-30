# 霞（Kasumi）1.0

2026年12月30日開発。C++17、探索1スレッドのUSIエンジン。自作の短い定跡と自己対局から学んだ係数を実行ファイルに内蔵しています。

朔との提出40局は1勝39敗。全10本との256局では47勝206敗、千日手2局、手数上限1局でした。勝ち越しは琥珀戦のみで、暫定10位です。[条件・全棋譜](results/README.md) ・ [設計](DESIGN.md) ・ [次回へ](HANDOFF.md)

## 利用方法

Apple SiliconのMacで、このディレクトリから実行します。ビルドはC++17対応のコンパイラとmake、テストはPython 3とリポジトリの検証基盤、ZIP作成はzipとunzipを使用します。

```sh
make -j4
make test
make dist
printf 'usi\nisready\nposition startpos\ngo movetime 1000\nquit\n' | ./Kasumi
```

ShogiHome等でUSIエンジンの追加を選び、kasumi/Kasumi を指定します。配布用の build/Kasumi-1.0-macOS-arm64.zip は別の空フォルダで展開し、中の Kasumi を選んでください。大文字小文字を区別しない環境ではリポジトリ直下の kasumi ディレクトリと展開先が衝突します。実行ファイルとZIPはGit管理外です。アドホック署名を検査しました。公証とGUI実機の確認はしていません。

| 設定 | 初期値 | 用途 |
|---|---:|---|
| USI_Hash | 64 | 置換表のMiB数。範囲1〜512。ほかに履歴・評価キャッシュを使用 |
| USI_Ponder | false | 予想応手が得られた時に bestmove に付加 |
| UseBook | true | 時計付き対局でのみ短い自作定跡を利用 |
| MoveOverhead | 50 | 1手の予算から引く通信余裕（ms）。高負荷の提出試験では130 |

解析には go infinite と stop、予測読みには go ponder と ponderhit または stop を使用します。go mate は詰み専用です。検査用の独自コマンド legal は全合法手を返します。探索情報には完了した反復の深さ、節点、得点、主変化を出します。通常探索での詰み表示は選択的探索による見通しです。
