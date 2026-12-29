# 朔（Saku）1.0

C++20で一から開発したUSI将棋エンジン。2世代の自己対局34,000局を生成し、玉からの距離や駒の支えに応じた評価を学習しました。提出版は既存8本と対局して170勝77敗、手数上限1局です。

[対局条件と全棋譜](results/README.md) ・ [設計](DESIGN.md) ・ [学習の再現](tools/README.md) ・ [候補の比較](results/TRIALS.md) ・ [引き継ぎ](HANDOFF.md)

## ビルドと起動

リポジトリ直下から実行します。回帰試験はPython 3の標準ライブラリとリポジトリ内の独立した検証コードを使います。

```sh
make -C saku -j4
make -C saku test
printf 'usi\nisready\nquit\n' | saku/Saku
```

Apple Silicon搭載Macでは `make -C saku dist` で `saku/build/Saku-1.0-macOS-arm64.zip` を作れます。ShogiHomeなどのUSIエンジン追加画面で、展開した Saku または `saku/Saku` を選択してください。登録名は Saku 1.0 です。定跡と評価係数を内蔵しているので、対局に学習データは不要です。バイナリとZIPはGit管理外です。macOSでの公証、GUIの実機操作、他のOSでの動作は未確認です。

## 設定と対応範囲

| USI設定 | 初期値 | 用途 |
|---|---:|---|
| USI_Hash | 64 | 置換表の容量指定（1〜1024 MiB、実容量は切り下げ） |
| MoveOverhead | 58 | 1手の通信と処理の余裕（0〜5000 ms）。順位戦では120 ms |
| UseBook | true | 自作の序盤手順を使用 |
| USI_Ponder | false | 読み筋に次の応手があれば予測手を出力 |

- 対局開始時に isready、usinewgame を送ります。position は startpos、または両玉を含む sfen に対応。千日手判定には moves でそれまでの手順を渡します。不正な局面を拒否した場合は直前の局面を維持します。
- 秒読み、加算、切れ負け、movetime、depth、nodes に対応。searchmoves は末尾に置きます。go infinite は stop、go ponder は ponderhit または stop で制御します。
- 詰将棋は go mate 1000 などでミリ秒を指定します。深さや時間で証明できないときは timeout を返します。最短手順の保証はありません。

[USI試験](tests/protocol.py) ・ [配布版の照合値](results/zip.sha) ・ [全エンジンの登録方法](../README.md)
