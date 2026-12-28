# 凪 1.0 の検証記録

2026年12月29日、提出版は `7dc162b`。評価専用局面を最初に `04a1a67` で固定した。試作版と[調整戦116局](TRIALS.md)は[別に再生・集計](audit-trials.txt)した。モデルの選定に使った対局は提出成績に含めない。

## 条件

Apple Silicon、macOS 27.3、Apple clang 21.0.0。各対局で両エンジンを再起動し、先後交替。双方とも通常探索1スレッド、置換表64 MiB、予測読みなし、MoveOverhead 100 ms。局面を送ってから go movetime の送信直前を起点に、bestmove を受信するまでを外部で測る。上限以上は時間切れ。USIクライアント自体の応答待ち打ち切りは timeout として別記する。局面送信後の未処理の入力やOSの待ち時間も影響する。

[開始手順](../tests/starts.txt)の1～20行目が76～95、21～24行目が96～99。角換わり、相掛かり、横歩取り、矢倉、四間飛車、三間飛車、中飛車、向かい飛車などを含む。旧76局面と同一の開始局面がないことを手番・盤・持駒で照合した。序盤の一部分や定跡との重複はある。1秒戦は定跡を使える早い局面から始めた。両条件で開始局面も異なるため、差を持ち時間だけの影響とは判断できない。

自己対局生成終了後の6時53分35秒に伊吹・暁・疾風との比較を同時開始。1相手につき最大2局ずつ、計6局まで。同一相手の300ミリ秒40局が完了したところから順次1秒8局へ移行。CPU固定なし。独立再生、検証用プログラムやビルドなどの作業が一部重なった。実時間測定につき結果には変動がある。

[比較プログラム](../tests/league.py)は既存の[USI審判](../../minamo/tests/match.py)に新しい手順を渡す。各行の opening の後に moves の手を適用する。各応答は着手、実測ミリ秒、最後の通知深さの順。candidate は凪、winner は勝者、0は先手、1は後手。勝敗がつかなければ null。理由 reason は no_moves（合法手なし）、resign（投了）、declaration（入玉宣言）、time（時間切れ）、illegal（反則）、perpetual（連続王手）、draw（千日手）、limit（開始手順以降256応答の上限）などを分ける。上限局に勝敗や引き分けの判定を付けない。

## 300ミリ秒、定跡なし

| 相手と全棋譜 | 凪先手 | 凪後手 | 凪の合計 | 最長応答 凪／相手（ms） |
|---|---|---|---|---|
| [伊吹](final-ibuki-300.jsonl) | 8勝11敗1上限 | 12勝8敗 | 20勝19敗1上限 | 267.140／220.771 |
| [暁](final-akatsuki-300.jsonl) | 10勝9敗1上限 | 11勝9敗 | 21勝18敗1上限 | 285.429／254.636 |
| [疾風](final-hayate-300.jsonl) | 10勝10敗 | 10勝10敗 | 20勝20敗 | 215.630／239.974 |

[全120局を再生](audit-300.txt)。合法手なし118、手数上限2（対伊吹84、対暁94、いずれも凪先手）。反則、時間切れ、連続王手反則、千日手は0。

[全候補手の照合](compare-300.txt)では開始手順と終局を含めた16,447局面について、1,275,828合法手、王手・取り・成り・回避の各集合、王手状態、入玉宣言が独立審判と一致した。

## 動作確認

- [平手の合法手列](deep.txt)は1～6手の既知値と一致。6手では547,581,517通り。打ち歩詰め、二歩、王手放置、成りと行き所、宣言点などは[規則](../tests/rules.cpp)、千日手と連続王手は[探索](../tests/search.cpp)の試験で確認した。初期局面以外の全局面を網羅したわけではない。
- [外部時計による計測](clocks.txt)で秒読み143応答、加算140応答、切れ負け133応答、超過なし。残り余裕の最小は順に38.927、46.251、655.078ミリ秒。初期の高負荷な調整戦で両エンジンに超過があったため、最終戦は学習後に開始した。
- USIの10試験、[1・3・7手詰めを両向きで検算](proofs.txt)。[終盤60問](puzzles.txt)は1問150ミリ秒、詰み28問の330応手を確認、最長13手。不詰回答22問は独立に証明しておらず、10問は時間または探索制限で未解決。
- [伊吹の敗戦](DEFENSE.md)の150手目からの応手木を独立審判で確認した。通常の詰み予測や評価値とは区別する。
- ルートの `make -j4` と `make test` に全6本が合格。統合コミット ad54667 を git archive で空のディレクトリに展開し、`make -j1` で6本のバイト列の一致を確認し再度 `make test` に合格した。その後、開始61の応手木の検査を追加し凪のテストを再度実行した。
- 5b7ff4f を別ディレクトリで `-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all -std=c++20 -Isrc -pthread` でビルド。C++の規則・評価・探索・専用詰み・一手詰みの各試験、USI起動と無限解析停止、18,000節点×8局面×3回で異常はなかった。
- 配布ZIPを別の場所へ展開して実行権限、アドホック署名、バイト一致とUSIの10試験を確認。GUI実機・公証・他OSの動作は未検証。

## 識別情報

| 対象 | SHA-256 |
|---|---|
| 凪 | `0469926f66a714898fee4e2085258b5d27d932bad62e88dba017d91f6e50fe86` |
| 配布ZIP | `ba5f8e5775f799dcae41dc45e505c34bc52aac56f70b48b43937bbadcbad04d4` |
| 伊吹 | `3b1a26fa5a78395d2d3e99275c6f91d71f6feff2e86a998e620882edddeb1665` |
| 暁 | `32e8b4d88bd5fca8f8c7c89390ede7649474e36f0285d3e028f3181d88094ef3` |
| 疾風 | `2090eb4484ce3d592c4e3863012d8c9efddf6d28994a1054bb8e5a5a351f894b` |

## 再現

nagi で実行。再測定結果は build に置く。下記は伊吹に対する手順。対戦相手を ../akatsuki/Akatsuki と ../hayate/Hayate に置き換え、出力ファイル名も相手ごとに変えて並行する。

```sh
make -j4 Nagi build/enumerate-test build/bench build/check-net
python3 tests/league.py verify
python3 tests/league.py play ./Nagi ../ibuki/Ibuki --ms 300 --overhead 100 --workers 2 --offset 76 --pairs 20 --no-book >build/ibuki-300.jsonl
python3 tests/league.py play ./Nagi ../ibuki/Ibuki --ms 1000 --overhead 100 --workers 2 --offset 96 --pairs 4 >build/ibuki-1000.jsonl
python3 tests/league.py audit results/*.jsonl
python3 tests/league.py compare results/final-*.jsonl
python3 tests/check_net.py ../ibuki/results/final-*.jsonl
ENGINE=./Nagi python3 ../hayate/tests/clocks.py
ENGINE=./Nagi python3 ../akatsuki/tests/load.py
python3 ../minamo/tests/endgames.py ./Nagi --ms 150
python3 ../ibuki/tests/bench.py 400000 build/bench
```
