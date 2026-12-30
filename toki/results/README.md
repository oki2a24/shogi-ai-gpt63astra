# 鴇 1.0 の提出版対局

2026年12月30日、**75勝144敗、手数上限1局**。朔に9勝31敗。水面と琥珀に勝ち越し、全10本中8位となった。[集計](summary.txt) ・ [各局の再生検査](audit.txt) ・ [全候補の独立照合](compare.txt)

## 条件

- macOS 27.3 arm64、Apple clang 21、C++20。[鴇と対戦相手のSHA-256](engines.sha)。鴇の係数は771a6b7、[測定計画](../tests/league.py)は515becbで提出対局前に固定した。[調整用108局](TRIALS.md)は除外した。
- 各局は両エンジンを新たに起動し、同じ開始手順で先後交替。各1探索スレッド、置換表64 MiB、通信余裕130 ms、1手ごとの固定上限で対称。最大10局並列。CPU固定なし。自己対局生成の末尾、再学習、別作業先のビルド、各種検査と一部重なり、OSの待ちも応答時間に含まれる。実時間の再測定で手順や勝敗が変わることがある。
- 235 msは[開始138〜149](../tests/starts.txt)の新規12局面。33e6af1で開発前に独立審判と重複を検査した。相掛かり、四間飛車、角換わり、横歩取り、矢倉、三間飛車、中飛車、相振り飛車、向かい飛車など。水面と琥珀は138〜141の4組。他7本は各12組。合計184局で70勝113敗・上限1局。
- 350 msは朔・凪・響と従来の開始96・97を使用。双方定跡なしで3勝9敗、双方ありで1勝11敗。780 msは朔と98〜101、凪と98・99で双方定跡あり、合計1勝11敗。「有」は設定を指し、すべての手順で定跡を引いたとは限らない。時計、戦型、相手が異なる条件の合計から定跡単独の効果は判定できない。
- 219局は合法手なしで決着。凪戦の開始139で鴇後手の1局が開始後256応答に達した。時間切れ・反則・千日手・連続王手の反則・入玉宣言は双方0。鴇12,644応答、相手12,609応答。開始手順を含めて28,374局面、2,173,153合法手が独立審判と一致した。

## 全棋譜

時刻の単位はミリ秒、勝敗は鴇から見た値。各JSONLは1行1局。indexは開始番号、openingは開始手順、candidateは鴇の先後（0先手、1後手）、movesは各手のUSI表記・応答時間・報告深さ。winnerとreasonは勝者と終局理由。

| 相手と棋譜 | 1手上限と定跡 | 鴇先手 | 鴇後手 | 計 | 最大応答 鴇 / 相手 |
|---|---|---|---|---|---|
| [朔](final-saku-new.jsonl) | 新規235無 | 4勝8敗 | 3勝9敗 | 7勝17敗 | 135.119 / 130.174 |
| [朔](final-saku-off.jsonl) | 350無 | 0勝2敗 | 1勝1敗 | 1勝3敗 | 259.444 / 246.219 |
| [朔](final-saku-on.jsonl) | 350有 | 0勝2敗 | 0勝2敗 | 0勝4敗 | 248.874 / 247.542 |
| [朔](final-saku-long.jsonl) | 780有 | 0勝4敗 | 1勝3敗 | 1勝7敗 | 708.555 / 684.351 |
| [凪](final-nagi-new.jsonl) | 新規235無 | 7勝5敗 | 2勝9敗・上限1 | 9勝14敗・上限1 | 145.991 / 128.277 |
| [凪](final-nagi-off.jsonl) | 350無 | 0勝2敗 | 0勝2敗 | 0勝4敗 | 244.122 / 242.537 |
| [凪](final-nagi-on.jsonl) | 350有 | 0勝2敗 | 0勝2敗 | 0勝4敗 | 252.291 / 259.755 |
| [凪](final-nagi-long.jsonl) | 780有 | 0勝2敗 | 0勝2敗 | 0勝4敗 | 760.643 / 703.251 |
| [響](final-hibiki-new.jsonl) | 新規235無 | 5勝7敗 | 4勝8敗 | 9勝15敗 | 137.099 / 125.091 |
| [響](final-hibiki-off.jsonl) | 350無 | 1勝1敗 | 1勝1敗 | 2勝2敗 | 250.814 / 238.458 |
| [響](final-hibiki-on.jsonl) | 350有 | 0勝2敗 | 1勝1敗 | 1勝3敗 | 254.601 / 249.930 |
| [伊吹](final-ibuki-new.jsonl) | 新規235無 | 3勝9敗 | 2勝10敗 | 5勝19敗 | 133.507 / 135.184 |
| [暁](final-akatsuki-new.jsonl) | 新規235無 | 4勝8敗 | 4勝8敗 | 8勝16敗 | 136.507 / 139.341 |
| [澪](final-mio-new.jsonl) | 新規235無 | 3勝9敗 | 5勝7敗 | 8勝16敗 | 163.607 / 141.515 |
| [疾風](final-hayate-new.jsonl) | 新規235無 | 6勝6敗 | 5勝7敗 | 11勝13敗 | 148.908 / 133.038 |
| [水面](final-minamo-new.jsonl) | 新規235無 | 4勝0敗 | 4勝0敗 | 8勝0敗 | 146.617 / 192.697 |
| [琥珀](final-kohaku-new.jsonl) | 新規235無 | 2勝2敗 | 3勝1敗 | 5勝3敗 | 124.797 / 223.916 |

## 確認手順

リポジトリ直下で全体をビルドし、toki で実行する。第1行は先後と測定条件、第2行は保存済み応答による全局再生、第3行は指さなかったものも含めた合法手・王手・取りと成り・宣言の照合を行う。

```sh
python3 tests/league.py verify
python3 tests/contest.py audit results/final-*.jsonl
python3 tests/contest.py compare results/final-*.jsonl
```

同じ対戦を再実行する際は、新しい空の作業先を使う。既存結果があれば対局生成は始めない。

```sh
mkdir -p build/retry/results
ln -s ../../tests build/retry/tests
(cd build/retry && python3 tests/league.py play 10 && python3 tests/league.py verify)
```

[自己対局と学習](../tools/README.md) ・ [6手までの全数](tree.txt) ・ [提出ZIPの照合値](zip.sha)

## 単体検証と再測定

- [過去の朔の新規160局](past.txt)を使い、鴇の22,055局面、1,704,297合法手を照合した。提出版とは別の検査。下の再測定は toki で行う。
- [詰将棋60問](puzzles.txt)は各165 ms。28問の詰みについて333応手を別実装で検算し、最長13手。不詰回答22、時間切れ10。別試行の[不詰検査](refute.txt)では1問1.5秒で13問確認し、未確認の9問だけ[12秒の再検査](deeper.txt)を行い4問追加で確認した。計17問確認、6・21・38・39・46番の5問は未確認。時間と深さの制限は不詰の根拠にしていない。
- [外部時計](clocks.txt)は秒読み147応答、加算105応答、切れ負け145応答。最小余裕は順に35.551、533.186、297.791 ms。[7並列負荷](load.txt)で140 msを448回、最長88.470 ms、stopは最大1.300 ms（切り上げ）。超過なし。
- [提出版の速度](bench.txt)は8局面、各40万節点、3回の実時間中央値で毎秒1,457,302節点、深さ9〜16。主変化は独立に再生。比較対局終了後に実施した。[サニタイザ](safe.txt) は規則、評価、探索、固定局面4題を検査。[再ビルド](rebuild.txt)は f09cf86 の git archive を別作業先でビルド・テストし、10本と配布ZIPのハッシュが一致した。

```sh
python3 tests/contest.py compare ../saku/results/main-*-new.jsonl
python3 ../minamo/tests/endgames.py ./Toki --ms 165
python3 tests/refute.py
python3 tests/deeper.py
ENGINE="$PWD/Toki" python3 ../hayate/tests/clocks.py
ENGINE="$PWD/Toki" python3 ../akatsuki/tests/load.py
make build/measure
python3 ../ibuki/tests/bench.py 400000 build/measure
for unit in spec search value measure; do
  c++ -std=c++20 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -Isrc -pthread tests/$unit.cpp -o build/check-$unit
done
build/check-spec && build/check-search && build/check-value
head -4 tests/starts.txt | build/check-measure 50000
```

[不詰回答を抽出する試験](../tests/refute.py)は実行ごとに回答が変わり得る。[長時間の再検査](../tests/deeper.py)は保存済みの初回結果を使い、対象を固定した。
