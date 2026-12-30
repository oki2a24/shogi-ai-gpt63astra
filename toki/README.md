# 鴇（Toki）1.0

C++20で作成した単体USI将棋エンジン。盤上で隣接する駒の組、玉周囲の攻守と退路、持駒の組み合わせを評価します。自作定跡と学習済みの整数係数を実行ファイルに内蔵しています。

提出版220局は75勝144敗、手数上限1局。朔に9勝31敗、水面に8勝0敗、琥珀に5勝3敗でした。

[技術設計](DESIGN.md) ・ [対戦とテスト](results/README.md) ・ [候補ごとの調整結果](results/TRIALS.md) ・ [学習と再現](tools/README.md) ・ [次の開発へ](HANDOFF.md)

## 使い方

リポジトリ直下で以下を実行します。テストには Python 3 とリポジトリ内の検証コードを使います。

```sh
make -C toki -j4
make -C toki test
printf 'usi\nisready\nquit\n' | toki/Toki
```

Apple Silicon 搭載Mac向けのZIPを作るには `make -C toki dist` を実行します。`toki/build/Toki-1.0-macOS-arm64.zip` を展開し、ShogiHomeなどのUSIエンジン追加画面から Toki を選択します。ビルドした `toki/Toki` を直接選んでも動作します。識別名は Toki 1.0 です。対局に外部ファイルは不要です。

[ZIPの照合値](results/zip.sha)と[実行ファイルの照合値](results/engines.sha)を記録しています。バイナリ・ZIPはGit管理外です。GUI画面での操作、macOSの公証、他OSでの動作は未確認です。

## USI設定

| 項目 | 初期値 | 対応範囲 |
|---|---:|---|
| USI_Hash | 64 | 1〜1024 MiB。実容量は2の累乗へ切り下げ |
| USI_Ponder | false | 有効時は主変化の2手目があれば予測手として返す |
| UseBook | true | 制限時間つきの通常対局で内蔵手順を使う |
| MoveOverhead | 52 | 0〜5000 ms。提出対局では双方130 ms |

- position は startpos または両玉を含む sfen と、その後の moves を受理します。千日手の判定には手順を渡してください。入力を拒否したときは直前の正常な局面を保持します。
- 秒読み、加算、切れ負け、movetime、depth、nodes、infinite、ponder、stop、ponderhit に対応します。候補制限の searchmoves は go の末尾に置きます。
- 詰将棋は `go mate 1000` のようにミリ秒で指定できます。解答は最短保証なし。探索の打ち切りは timeout です。不詰の独立検査には未確認の問題が残ります。

[リポジトリ全体の順位・ビルド・登録方法](../README.md)
