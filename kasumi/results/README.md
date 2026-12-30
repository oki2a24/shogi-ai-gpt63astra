# 霞の提出版と検証

2026年12月30日、[16時27分20秒〜16時32分55秒](start.txt)。実装と統合のコミットは 9341dab。対局前後で[全バイナリとZIPのSHA-256](final.sha)が一致した。[調整156局](TRIALS.md)は含めない。

## 対局結果

霞から見て47勝206敗、千日手2局、手数上限1局。時間切れ、通信のタイムアウト、反則、連続王手の反則、入玉宣言、合法手がある局面での投了はすべて0。決着した253局の終了理由は no_moves。勝ち越しは琥珀のみ。朔に1勝39敗で首位更新はできなかった。

| 相手と棋譜 | 勝 | 敗 | 千日手 | 手数上限 |
|---|---:|---:|---:|---:|
| 朔 [235無](final-saku-main.jsonl) | 1 | 23 | 0 | 0 |
| 朔 [340無](final-saku-off.jsonl) | 0 | 6 | 0 | 0 |
| 朔 [340有](final-saku-on.jsonl) | 0 | 6 | 0 | 0 |
| 朔 [650有](final-saku-long.jsonl) | 0 | 4 | 0 | 0 |
| [凪](final-nagi-main.jsonl) | 2 | 22 | 0 | 0 |
| [響](final-hibiki-main.jsonl) | 1 | 23 | 0 | 0 |
| [伊吹](final-ibuki-main.jsonl) | 1 | 22 | 1 | 0 |
| [暁](final-akatsuki-main.jsonl) | 1 | 23 | 0 | 0 |
| [澪](final-mio-main.jsonl) | 2 | 21 | 1 | 0 |
| [疾風](final-hayate-main.jsonl) | 3 | 21 | 0 | 0 |
| [鴇](final-toki-main.jsonl) | 6 | 18 | 0 | 0 |
| [水面](final-minamo-main.jsonl) | 8 | 15 | 0 | 1 |
| [琥珀](final-kohaku-main.jsonl) | 22 | 2 | 0 | 0 |

[事前計画](../tests/league.py)は6cd2c32で確定。[鴇の開始138〜149](../../toki/tests/starts.txt)に自作の続き3〜4手を加えた150〜161を独立審判で過去の開始局面と照合した。相掛かり、振り飛車、角換わり、横歩取り、矢倉などを含む。主試験は全10本に各12組、235 ms、双方定跡無効。朔とは開始0〜2で340 msの定跡ありとなし、0〜1で650 msの定跡ありを追加。有効でも定跡に命中するとは限らない。どの条件も同じ局面で先後交替。調整は50〜55。

各局でプロセスを新しくし、探索各1スレッド、USI_Hash 64 MiB、MoveOverhead 130 ms、予測読みなし。主試験の実質予算は約105 ms。go movetime に対する外部時計で判定。開始手順以降256応答で上限とした。最大8局並行、CPU固定なし。検証、ビルド等も一部重なった。1行1局のJSONで opening が開始手順、moves は手・外部時間ms・完了深さの順、candidate と winner は先手0・後手1。引き分けの winner は null。終了順のため再測定時の行順は変わる。

[条件照合と集計](report.txt)の各エンジン名の下は霞0・相手1の順で、応答数・平均深さ・最長応答ms。朔戦は平均9.887対11.370で、深さの定義は各実装に依存する。全提出局で霞の最小時間余裕60.684 ms。[独立照合](audit.txt)では対局開始後の全23,254応答について、直前局面の全合法手集合1,747,392手が一致した。重複局面を含む。

## 個別検証

- [平手1〜6手](perft.txt)は既知の総数に一致。[局面テスト](../tests/rules.cpp)と[反復試験](../tests/search.cpp)で二歩、打ち歩詰め、ピン、任意成りと強制成り、宣言点数、通常の反復と連続王手を検査。
- [詰将棋60問](endgames.txt)は180 msで19問の全107応手を確認、最長7手。不詰回答13問、時間切れ28問。[500 msでの別試行](proofs.txt)は21問の全165応手と13問の不詰を独立検証、26問時間切れ。分岐の再問い合わせは3秒、不詰検査は各4秒以内を目安に全王手に対して王手が尽きる応手を確認した。
- [8プロセスの負荷試験](load.txt)は他の調整戦にも重なる条件で、各64回の中央値と最大値をmsで記録。余裕設定60 ms、秒読み145 msに最長144.887 msで超過なし。加算は残り260 msと加算130 ms、切れ負けは残り4200 ms。無限解析からの停止は最長18.079 ms。秒読みにはほとんど余裕がなく、負荷やOS待ちに注意。
- [通局の時計検査](timegame.jsonl)は同じ提出版同士の平手で、定跡なし、余裕50 ms、3局並行。秒読み135 msで113応答、初期2500 ms・加算80 msで131応答、5000 ms切れ負けで153応答。各応答は指し手、使用可能な時間、実測時間（ms）。3局とも詰みで終了し、超過なし。外部時計で局面送信から応答までを測り、加算は着手後に増やした。各1局であり、高負荷時の応答保証はできない。提出戦の勝敗には含めない。
- [10万節点を上限にした8局面](bench-final.txt)では最後に完了した反復の深さ9〜15、表示NPSの中央値約77.8万。各局面1回、提出対局と一部並行。時間制限での深さや棋力とは区別する。[敗戦の読み直し](branch.txt)は[設計](../DESIGN.md)参照。
- [再ビルド](rebuild.txt)では git archive 9341dab を空ディレクトリへ展開し、make -C kasumi -j2 test dist を実行。提出バイナリとZIPがそれぞれバイト一致し、別フォルダに展開した実行ファイルの権限、codesign --verify、USI初期化を確認。

## 再実行

kasumi で実行する。提出戦を再測定する場合は既存の棋譜を保護するため、空の results を持つ別の作業コピーで python3 tests/league.py run を使う。下記の検査と集計は収録した棋譜が必要。

```sh
make test
make build/perft && build/perft
python3 tests/report.py
python3 tests/audit.py results/final-*.jsonl
python3 tests/bench.py ./Kasumi
python3 tests/branch.py
python3 tests/clocks.py
python3 tests/timegame.py
python3 ../minamo/tests/endgames.py ./Kasumi --ms 180
python3 tests/proofs.py
```
