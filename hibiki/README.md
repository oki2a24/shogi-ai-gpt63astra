# 響（Hibiki）1.0

2026年12月29日開発。盤上の駒の支えと当たり、玉の周囲の攻防、持駒と退路の関係を2世代の自己対局で学習した C++20 の将棋AI。対局は1スレッド。係数と短い自作定跡を内蔵し、実行時に外部データや Python は不要。

## 利用方法

Apple Silicon 搭載 Mac では `hibiki/Hibiki` を ShogiHome などのUSIエンジンとして追加する。配布用は `hibiki/build/Hibiki-1.0-macOS-arm64.zip`。展開して Hibiki を指定する。アドホック署名の検証と標準入出力からの動作を確認済み。Apple の公証とGUI実機での操作は未確認。

```sh
# リポジトリのルートから
make -C hibiki -j4
make -C hibiki test
make -C hibiki dist
```

ビルドには clang++ などの128ビット整数対応コンパイラ、make を使用する。dist は macOS arm64 用で zip と unzip が必要。テストには Python 3 標準ライブラリとリポジトリ内の独立検査プログラムを使う。全8本をまとめて試すときはルートで `make -j4` と `make test`。

| USI設定 | 初期値 | 内容 |
|---|---:|---|
| USI_Hash | 64 | 1〜1024 MiB、2の累乗に切り下げ |
| MoveOverhead | 55 | 通信等に残すミリ秒、0〜5000 |
| UseBook | true | 固定時間・対局時計を指定した実戦向けの分岐 |
| USI_Ponder | false | 主変化の2手目があれば予測応手を通知 |

標準入力で `usi` → `isready` → `usinewgame` → `position startpos` → `go depth 6` の順に行を送り、bestmove を待ってから `quit`。SFENは両玉が必要。解析は depth、nodes、infinite、候補は末尾の searchmoves。stop、ponderhit、秒読み、加算、切れ負けと go mate に対応。入玉は27点法（先手28、後手27）。無限解析は深さ上限に達しても停止指示を待つ。

[設計と制約](DESIGN.md) ・ [自己対局の再生成](tools/README.md) ・ [提出版の検証](results/README.md) ・ [引き継ぎ](HANDOFF.md)
