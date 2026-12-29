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

## 提出版の全結果

上位4本との対局は16時37分18秒に終了。水面と琥珀は開始100～103で各8局、230ms、定跡なし。他の条件は主試験と同じ。上位のうち2本が終了した時点で各2局ずつ開始し、16時36分54秒～37分59秒に実施した。

| 対戦相手 | 新規230ms無 | 共通230ms無 | 共通230ms有 | 共通350ms無 | 共通350ms有 | 全条件 |
|---|---|---|---|---|---|---|
| 凪 | [7勝17敗](final-nagi-new.jsonl) | [0勝4敗](final-nagi-short-off.jsonl) | [1勝3敗](final-nagi-short-on.jsonl) | [0勝3敗・上限1](final-nagi-long-off.jsonl) | [1勝3敗](final-nagi-long-on.jsonl) | 9勝30敗・上限1 |
| 伊吹 | [9勝14敗・上限1](final-ibuki-new.jsonl) | [1勝3敗](final-ibuki-short-off.jsonl) | [1勝3敗](final-ibuki-short-on.jsonl) | [1勝3敗](final-ibuki-long-off.jsonl) | [1勝3敗](final-ibuki-long-on.jsonl) | 13勝26敗・上限1 |
| 暁 | [8勝16敗](final-akatsuki-new.jsonl) | [2勝2敗](final-akatsuki-short-off.jsonl) | [0勝4敗](final-akatsuki-short-on.jsonl) | [3勝1敗](final-akatsuki-long-off.jsonl) | [1勝3敗](final-akatsuki-long-on.jsonl) | 14勝26敗 |
| 疾風 | [16勝8敗](final-hayate-new.jsonl) | [2勝2敗](final-hayate-short-off.jsonl) | [2勝2敗](final-hayate-short-on.jsonl) | [3勝1敗](final-hayate-long-off.jsonl) | [0勝4敗](final-hayate-long-on.jsonl) | 23勝17敗 |
| 水面 | [6勝2敗](final-minamo-extra.jsonl) | — | — | — | — | 6勝2敗 |
| 琥珀 | [8勝0敗](final-kohaku-extra.jsonl) | — | — | — | — | 8勝0敗 |

[全棋譜の再集計](audit.txt)で176局、21,921応答、澪の73勝101敗・手数上限2局。合法手なし172局、時間切れ1局、伊吹の入玉宣言1局、上限2局。千日手、連続王手反則、その他の反則、投了、通信途絶はなし。主試験に加えて凪戦の開始97先手（350ms定跡なし）も上限。宣言は開始97先手（350ms定跡あり）で伊吹が172応答目に行った。

[上位4本](candidates.txt)と[水面・琥珀](extra-check.txt)の全局で開始手順から独立実装と照合。延べ23,240局面・1,779,869合法手で、全合法手、王手、取り・成り・回避、王手状態と入玉宣言が一致した。

同じ2局面だけで4相手を合わせると、230ms定跡なし5勝11敗、あり4勝12敗。350msなし7勝8敗・上限1、あり3勝13敗。定跡有効時が悪かった。双方の定跡を同時に切り替えたため、澪の定跡単独の効果は不明。全試験の勝敗には同じ開始局面の反復がある。試験条件全般への一般化や人間のレーティング換算はしない。

### 追試と手順

凪戦の時間切れを含む組だけを先後とも、上位4本の終了後に1局ずつ再測定した。水面・琥珀の対局の一部と並行。[追試棋譜](recheck.jsonl)は[2敗、澪の最長135.279ms](recheck.txt)。初回の記録を置換しない。超過が再現しなかったことは、負荷だけが原因と証明するものではない。

```sh
python3 tests/games.py play ./Mio ../nagi/Nagi --offset 102 --pairs 1 --workers 1 --ms 230 --overhead 100 --no-book
python3 tests/games.py play ./Mio ../minamo/Minamo --offset 100 --pairs 4 --workers 2 --ms 230 --overhead 100 --no-book
python3 tests/games.py play ./Mio ../kohaku/Kohaku --offset 100 --pairs 4 --workers 2 --ms 230 --overhead 100 --no-book
```

## 時計・負荷・探索速度

- [標準時計](clocks.txt)は初期600ms＋秒読み180msが132応答、1,200ms＋加算100msが102応答、5秒切れ負けが162応答。合計396応答で超過なし。
- [7並列試験](load.txt)は通信余裕の既定値55ms、1手140msで448応答。最長130.205ms、超過なし。無限解析を途中で停止する448回の応答は最長27.941ms。実戦の超過と、この別試験の結果を区別する。
- [固定節点試験](bench.txt)は提出版を対局終了後に計測。8局面各40万節点を3回、実時間中央値は毎秒1,010,522節点。深さ10～15で全回の節点数・得点・主変化が一致。各局面で履歴と64 MiBの置換表を消去。定跡、USI入出力、専用詰み探索は含まない。節点の数え方が異なる他エンジンと単純比較できない。

## 先後とも落とした局面の再探索

[比較プログラム](../tests/contrast.py)を `python3 tests/contrast.py` で実行する。[手順と得点](contrast.txt)は同じ提出版で、着手を1つに制限するたびに新しいプロセスと64 MiBの置換表を使い、読み筋を独立審判で再生した。表示する値は手番側の cp。対局相手の評価値を利用していない。

- 開始100では凪と暁の両方に両敗。澪と凪は先手で2五歩を選び、暁は角交換を選んだ。澪の6万節点ではそれぞれ129と53、36万節点では98と65。凪と同じ手でもその後の展開が異なる。初手の選択だけで両敗の説明はつかない。
- 開始110では暁と疾風の両方に両敗。澪が選んだ7六歩は81から21に低下し、暁の6八玉は−153から−87、疾風の5八玉は−17から−5になった。読みに使える節点を6倍にしても澪は7六歩を高く評価したが、5八玉との差は98から26に縮んだ。両先手番で実際に後手から8六歩と突かれた。36万節点の7六歩の主変化では後手が4二玉を選んでいる。次は8六歩を固定して進め、早めの玉移動と飛車先交換の評価を比べる。5八玉が優ると確定したわけではない。
