# 澪 1.0 検証記録

2026年12月29日、Apple Silicon Mac、C++20。提出版のソースは `1432a3f`。[実行ファイルとZIPのSHA-256](binaries.txt)を保存。試作版の[24局](TRIALS.md)、学習と検証の[自己対局22,000局](../tools/README.md)を除外した。

## 比較設定

- 通常探索は双方1スレッド、USI_Hash 64 MiB、MoveOverhead 100ms、予測読みなし。1対局ごとに両プロセスを起動。先後交替で同一開始手順を使い、開始手順の後256応答で打ち切る。1手ごとに go movetime を送る直前から bestmove 受信までを外部で計り、上限以上は負けにする。
- 開発前の `c7f1326` で[新規12局面](../tests/openings)を固定した。相掛かり、角換わり、矢倉、四間飛車、三間飛車、中飛車、相振り飛車、横歩取りなどを含み、手番・盤・持駒で従来100局面との重複を排除。通常の定跡手順との部分的な重複はある。主試験は100～111、230ms、定跡なし。
- 追加の比較では従来の96（2六歩）と97（7六歩、8四歩）を各条件で共通に使う。この2局面を澪の調整戦には使っていない。230msと350msでそれぞれ定跡を無効・有効にした。各条件は2組に限り、定跡が有効でも該当局面を収録していなければ探索する。各相手の合計は同じ2局面を複数回含む。
- 自己対局生成後、16時30分39秒に開始。上位4本それぞれに2局並行、最大8局。CPU固定なし。別の検証、再ビルド等と重なる。各相手は主試験、短い時間の定跡無・有、長い時間の無・有の順。時間切れは初回成績に含め、追試を別に扱う。
- [独立審判](../../minamo/tests/match.py)で着手を検査。保存したJSONLの各行が1局。index は開始番号、candidate は澪の側（0先手、1後手）、winner は勝者または null。opening の後に moves の着手、応答ms、直近の探索深さが並ぶ。no_moves は合法手なし、time は時間切れ、timeout は通信途絶、illegal は反則、perpetual は連続王手反則、draw は千日手、limit は手数上限、declaration は宣言、resign は投了を表す。

## 主試験

| 相手と全棋譜 | 澪先手 | 澪後手 | 全24局 |
|---|---|---|---|
| [凪](final-nagi-new.jsonl) | 2勝10敗 | 5勝7敗 | 7勝17敗 |
| [伊吹](final-ibuki-new.jsonl) | 6勝6敗 | 3勝8敗・上限1 | 9勝14敗・上限1 |
| [暁](final-akatsuki-new.jsonl) | 6勝6敗 | 2勝10敗 | 8勝16敗 |
| [疾風](final-hayate-new.jsonl) | 7勝5敗 | 9勝3敗 | 16勝8敗 |

[96局の独立再生](audit-new.txt)。凪戦の開始102後手で澪が30応答目に2一から3三への桂跳ね（2a3c）に232.066msを使い、上限を2.066ms超過。伊吹戦の開始110後手が手数上限。残り94局は合法手なし。手数上限を千日手扱いにしていない。

## 再現

リポジトリ直下で make -j4 と make test。続いて mio ディレクトリで以下を実行する。出力先には既存ファイルを上書きしない新しいディレクトリを選ぶ。実時間の測定結果と勝敗は変動し得る。

```sh
python3 tests/series.py build/series
python3 tests/games.py audit results/final-*.jsonl
python3 tests/games.py compare results/final-*.jsonl
make build/speed
build/board deep
python3 ../ibuki/tests/bench.py 400000 build/speed
python3 ../minamo/tests/endgames.py ./Mio --ms 150
ENGINE=./Mio python3 ../hayate/tests/clocks.py
ENGINE=./Mio python3 ../akatsuki/tests/load.py
```

## 手の検査とビルド

- [平手の手列数](deep.txt)は1～6手の既知値に一致。6手547,581,517通り。提出版に対する独立照合のほか、開発初期にも[凪対伊吹の40局](check-start.txt)を照合した。
- ルートの make -j4 と make test が全7本で成功。統合後の `765ade1` を git archive から別の空ディレクトリに展開し、make -j1 で7本すべての実行ファイルがバイト一致。再度 make test に合格した。ZIPは展開して署名検査と、先後別の詰み全応手検査を含む11試験に合格した。
- -O1 -fsanitize=address,undefined -fno-sanitize-recover=all で規則、評価、探索、詰みのC++試験と各12,000節点×8局面×3回を実行し異常なし。全局面を網羅した結果ではない。
- [終盤60問](puzzles.txt)は1問150ms。詰み回答28問について、独立審判で348応手を追跡し最長13手まで確認した。24問の不詰回答は独立証明していない。8問は制限により未解決。
