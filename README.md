# 将棋AI

将棋AIの[継続強化](research/cycles/README.md)は、Macの計算待ちを除き1回20分です。小さな改善は自律的に進め、NNUE導入など大きな改良は試作前に相談します。[着手の判断](research/cycles/README.md#着手の判断)と[新版の判定と基準の切り替え](research/cycles/README.md#新版の判定と基準の切り替え)を毎回確認してください。

[第12回の本判定](research/cycles/012/README.md)で **朔（Saku）1.1** が朔1.0に204勝164敗16分（得点率55.21%）。凪・響戦と回帰試験を通過し、継続強化の比較基準になりました。

毎回一から開発する場合は、[従来のプロンプト（30分版・45分版）](prompts/README.md)を利用できます。

C++で開発したUSI将棋エンジン11系統12版を収録しています。従来の11版の総当たりでは朔1.0が暫定首位です。

2026年12月30日に追加した **霞（Kasumi）1.0** は提出256局で47勝206敗、千日手2局、手数上限1局でした。朔には1勝39敗。琥珀に勝ち越し、水面に負け越して暫定10位です。

[霞の全棋譜と測定条件](kasumi/results/README.md) ・ [次回への引き継ぎ](kasumi/HANDOFF.md) ・ [鴇の記録](toki/results/README.md) ・ [首位の朔の記録](saku/results/README.md)

## 実測による暫定順位

提出版同士の全55組1,580局を集計し、勝ち越した相手の数で並べています。開発日は各エンジンの最初の実装コミットの日付です。凪・響までの8本の開発モデルと未確認だった推論設定は利用者の申告を反映しました。朔と鴇は各回で確認できたモデル名を記し、推論設定は利用者指定の未確認時の表記に従いました。霞の推論設定は確認できていません。

| 順位 | エンジン | 開発日 | 開発モデル | 推論設定 | 主な特徴と技術資料 |
|---:|---|---|---|---|---|
| 未確定 | [朔 Saku 1.1](saku-1.1/README.md) | 2027-01-02 | Codex | 未確認 | [静的評価による打ち切り条件を調整](research/cycles/012/README.md) |
| 1 | [朔 Saku 1.0](saku/README.md) | 2026-12-30 | GPT-6（Codex） | Max（未確認） | [2世代34,000局、玉からの距離別に利きを評価、直前2手の組で評価を補正](saku/DESIGN.md) |
| 2 | [凪 Nagi 1.0](nagi/README.md) | 2026-12-29 | GPT-6.3 Astra | Max | [2世代3万局、守備の連携・持駒別の退路、静止探索の入口で移動と駒打ちの詰みを確認](nagi/DESIGN.md) |
| 3 | [響 Hibiki 1.0](hibiki/README.md) | 2026-12-29 | GPT-6.3 Astra | Max | [2世代27,000局、駒の支えと当たりの方向別評価、1・2・4手前の応手履歴、王手候補の事前判定](hibiki/DESIGN.md) |
| 4 | [伊吹 Ibuki 1.0](ibuki/README.md) | 2026-12-28 | GPT-6.3 Astra | Max | [自己対局24,000局、歩形と両玉ごとの対局中の評価補正、駒打ちの一手詰め](ibuki/DESIGN.md) |
| 5 | [暁 Akatsuki 1.0](akatsuki/README.md) | 2026-12-28 | GPT-6.3 Astra | Max | [筋ごとのビット配置、2世代の自己対局、戦力別の玉周辺評価](akatsuki/DESIGN.md) |
| 6 | [澪 Mio 1.0](mio/README.md) | 2026-12-29 | GPT-6.3 Astra | Max | [2世代2万局、駒打ちの王手地点と退路、玉の周囲の駒と利き、詰み証明後の短縮](mio/DESIGN.md) |
| 7 | [疾風 Hayate 1.0](hayate/README.md) | 2026-12-27 | GPT-6.3 Astra | Max | [自己対局12,000局での評価補正、応手履歴と証明数探索](hayate/DESIGN.md) |
| 8 | [鴇 Toki 1.0](toki/README.md) | 2026-12-30 | GPT-6（Codex） | Max（未確認） | [自己対局31,400局を生成、隣接駒の組と退路別の利きを学習、置換表と履歴の影響を検査](toki/DESIGN.md) |
| 9 | [水面 Minamo 1.0](minamo/README.md) | 2026-12-26 | GPT-6.3 Astra | Max | [ビットボード、深さ優先証明数探索、利きの重なり](minamo/DESIGN.md) |
| 10 | [霞 Kasumi 1.0](kasumi/README.md) | 2026-12-30 | GPT-6（Codex） | 未確認 | [壁付き盤、駒交換の再帰評価、3世代32,800局から第1世代の係数を採用](kasumi/DESIGN.md) |
| 11 | [琥珀 Kohaku 1.0](kohaku/README.md) | 2026-12-26 | GPT-6.3 Astra | Ultra | [玉からの射線、反復深化、手作業による評価](kohaku/DESIGN.md) |

### 直接対局と全棋譜

各欄は左側のエンジンから見た成績です。対局の各組で同じ開始手順を使い、先後を入れ替えました。各局面で1手の上限と通信余裕を双方で揃えています。

| 対戦 | 勝 | 敗 | 千日手 | 手数上限 | 対局条件と記録 |
|---|---:|---:|---:|---:|---|
| 霞 対 朔 | 1 | 39 | 0 | 0 | [235無](kasumi/results/final-saku-main.jsonl) ・ [340無](kasumi/results/final-saku-off.jsonl) ・ [340有](kasumi/results/final-saku-on.jsonl) ・ [650有](kasumi/results/final-saku-long.jsonl) |
| 霞 対 凪 | 2 | 22 | 0 | 0 | [235無](kasumi/results/final-nagi-main.jsonl) |
| 霞 対 響 | 1 | 23 | 0 | 0 | [235無](kasumi/results/final-hibiki-main.jsonl) |
| 霞 対 伊吹 | 1 | 22 | 1 | 0 | [235無](kasumi/results/final-ibuki-main.jsonl) |
| 霞 対 暁 | 1 | 23 | 0 | 0 | [235無](kasumi/results/final-akatsuki-main.jsonl) |
| 霞 対 澪 | 2 | 21 | 1 | 0 | [235無](kasumi/results/final-mio-main.jsonl) |
| 霞 対 疾風 | 3 | 21 | 0 | 0 | [235無](kasumi/results/final-hayate-main.jsonl) |
| 霞 対 鴇 | 6 | 18 | 0 | 0 | [235無](kasumi/results/final-toki-main.jsonl) |
| 霞 対 水面 | 8 | 15 | 0 | 1 | [235無](kasumi/results/final-minamo-main.jsonl) |
| 霞 対 琥珀 | 22 | 2 | 0 | 0 | [235無](kasumi/results/final-kohaku-main.jsonl) |
| 鴇 対 朔 | 9 | 31 | 0 | 0 | [新規235無](toki/results/final-saku-new.jsonl) ・ [350無](toki/results/final-saku-off.jsonl) ・ [350有](toki/results/final-saku-on.jsonl) ・ [780有](toki/results/final-saku-long.jsonl) |
| 鴇 対 凪 | 9 | 26 | 0 | 1 | [新規235無](toki/results/final-nagi-new.jsonl) ・ [350無](toki/results/final-nagi-off.jsonl) ・ [350有](toki/results/final-nagi-on.jsonl) ・ [780有](toki/results/final-nagi-long.jsonl) |
| 鴇 対 響 | 12 | 20 | 0 | 0 | [新規235無](toki/results/final-hibiki-new.jsonl) ・ [350無](toki/results/final-hibiki-off.jsonl) ・ [350有](toki/results/final-hibiki-on.jsonl) |
| 鴇 対 伊吹 | 5 | 19 | 0 | 0 | [新規235無](toki/results/final-ibuki-new.jsonl) |
| 鴇 対 暁 | 8 | 16 | 0 | 0 | [新規235無](toki/results/final-akatsuki-new.jsonl) |
| 鴇 対 澪 | 8 | 16 | 0 | 0 | [新規235無](toki/results/final-mio-new.jsonl) |
| 鴇 対 疾風 | 11 | 13 | 0 | 0 | [新規235無](toki/results/final-hayate-new.jsonl) |
| 鴇 対 水面 | 8 | 0 | 0 | 0 | [新規235無](toki/results/final-minamo-new.jsonl) |
| 鴇 対 琥珀 | 5 | 3 | 0 | 0 | [新規235無](toki/results/final-kohaku-new.jsonl) |
| 朔 対 凪 | 26 | 18 | 0 | 0 | [新規240無](saku/results/main-nagi-new.jsonl) ・ [240無](saku/results/main-nagi-240off.jsonl) ・ [240有](saku/results/main-nagi-240on.jsonl) ・ [350無](saku/results/main-nagi-350off.jsonl) ・ [350有](saku/results/main-nagi-350on.jsonl) ・ [850有](saku/results/main-nagi-long.jsonl) |
| 朔 対 響 | 26 | 18 | 0 | 0 | [新規240無](saku/results/main-hibiki-new.jsonl) ・ [240無](saku/results/main-hibiki-240off.jsonl) ・ [240有](saku/results/main-hibiki-240on.jsonl) ・ [350無](saku/results/main-hibiki-350off.jsonl) ・ [350有](saku/results/main-hibiki-350on.jsonl) ・ [850有](saku/results/main-hibiki-long.jsonl) |
| 朔 対 伊吹 | 25 | 14 | 0 | 1 | [新規240無](saku/results/main-ibuki-new.jsonl) ・ [240無](saku/results/main-ibuki-240off.jsonl) ・ [240有](saku/results/main-ibuki-240on.jsonl) ・ [350無](saku/results/main-ibuki-350off.jsonl) ・ [350有](saku/results/main-ibuki-350on.jsonl) |
| 朔 対 暁 | 31 | 9 | 0 | 0 | [新規240無](saku/results/main-akatsuki-new.jsonl) ・ [240無](saku/results/main-akatsuki-240off.jsonl) ・ [240有](saku/results/main-akatsuki-240on.jsonl) ・ [350無](saku/results/main-akatsuki-350off.jsonl) ・ [350有](saku/results/main-akatsuki-350on.jsonl) |
| 朔 対 澪 | 33 | 7 | 0 | 0 | [新規240無](saku/results/main-mio-new.jsonl) ・ [240無](saku/results/main-mio-240off.jsonl) ・ [240有](saku/results/main-mio-240on.jsonl) ・ [350無](saku/results/main-mio-350off.jsonl) ・ [350有](saku/results/main-mio-350on.jsonl) |
| 朔 対 疾風 | 14 | 10 | 0 | 0 | [新規240無](saku/results/main-hayate-new.jsonl) |
| 朔 対 水面 | 7 | 1 | 0 | 0 | [新規240無](saku/results/main-minamo-new.jsonl) |
| 朔 対 琥珀 | 8 | 0 | 0 | 0 | [新規240無](saku/results/main-kohaku-new.jsonl) |
| 響 対 凪 | 21 | 23 | 0 | 0 | [230 新規・無](hibiki/results/final-nagi-new.jsonl) ・ [230 無](hibiki/results/final-nagi-230-off.jsonl) ・ [230 有](hibiki/results/final-nagi-230-on.jsonl) ・ [350 無](hibiki/results/final-nagi-350-off.jsonl) ・ [350 有](hibiki/results/final-nagi-350-on.jsonl) ・ [1000 有](hibiki/results/final-nagi-1000-on.jsonl) |
| 響 対 伊吹 | 24 | 16 | 0 | 0 | [230 新規・無](hibiki/results/final-ibuki-new.jsonl) ・ [230 無](hibiki/results/final-ibuki-230-off.jsonl) ・ [230 有](hibiki/results/final-ibuki-230-on.jsonl) ・ [350 無](hibiki/results/final-ibuki-350-off.jsonl) ・ [350 有](hibiki/results/final-ibuki-350-on.jsonl) |
| 響 対 暁 | 25 | 14 | 0 | 1 | [230 新規・無](hibiki/results/final-akatsuki-new.jsonl) ・ [230 無](hibiki/results/final-akatsuki-230-off.jsonl) ・ [230 有](hibiki/results/final-akatsuki-230-on.jsonl) ・ [350 無](hibiki/results/final-akatsuki-350-off.jsonl) ・ [350 有](hibiki/results/final-akatsuki-350-on.jsonl) |
| 響 対 澪 | 29 | 11 | 0 | 0 | [230 新規・無](hibiki/results/final-mio-new.jsonl) ・ [230 無](hibiki/results/final-mio-230-off.jsonl) ・ [230 有](hibiki/results/final-mio-230-on.jsonl) ・ [350 無](hibiki/results/final-mio-350-off.jsonl) ・ [350 有](hibiki/results/final-mio-350-on.jsonl) |
| 響 対 疾風 | 24 | 16 | 0 | 0 | [230 新規・無](hibiki/results/final-hayate-new.jsonl) ・ [230 無](hibiki/results/final-hayate-230-off.jsonl) ・ [230 有](hibiki/results/final-hayate-230-on.jsonl) ・ [350 無](hibiki/results/final-hayate-350-off.jsonl) ・ [350 有](hibiki/results/final-hayate-350-on.jsonl) |
| 響 対 水面 | 8 | 0 | 0 | 0 | [230 新規・無](hibiki/results/final-minamo-new.jsonl) |
| 響 対 琥珀 | 8 | 0 | 0 | 0 | [230 新規・無](hibiki/results/final-kohaku-new.jsonl) |
| 澪 対 凪 | 9 | 30 | 0 | 1 | [新規24局](mio/results/final-nagi-new.jsonl) ・ [230無](mio/results/final-nagi-short-off.jsonl) ・ [230有](mio/results/final-nagi-short-on.jsonl) ・ [350無](mio/results/final-nagi-long-off.jsonl) ・ [350有](mio/results/final-nagi-long-on.jsonl) |
| 澪 対 伊吹 | 13 | 26 | 0 | 1 | [新規24局](mio/results/final-ibuki-new.jsonl) ・ [230無](mio/results/final-ibuki-short-off.jsonl) ・ [230有](mio/results/final-ibuki-short-on.jsonl) ・ [350無](mio/results/final-ibuki-long-off.jsonl) ・ [350有](mio/results/final-ibuki-long-on.jsonl) |
| 澪 対 暁 | 14 | 26 | 0 | 0 | [新規24局](mio/results/final-akatsuki-new.jsonl) ・ [230無](mio/results/final-akatsuki-short-off.jsonl) ・ [230有](mio/results/final-akatsuki-short-on.jsonl) ・ [350無](mio/results/final-akatsuki-long-off.jsonl) ・ [350有](mio/results/final-akatsuki-long-on.jsonl) |
| 澪 対 疾風 | 23 | 17 | 0 | 0 | [新規24局](mio/results/final-hayate-new.jsonl) ・ [230無](mio/results/final-hayate-short-off.jsonl) ・ [230有](mio/results/final-hayate-short-on.jsonl) ・ [350無](mio/results/final-hayate-long-off.jsonl) ・ [350有](mio/results/final-hayate-long-on.jsonl) |
| 澪 対 水面 | 6 | 2 | 0 | 0 | [230 ms・定跡なし8局](mio/results/final-minamo-extra.jsonl) |
| 澪 対 琥珀 | 8 | 0 | 0 | 0 | [230 ms・定跡なし8局](mio/results/final-kohaku-extra.jsonl) |
| 凪 対 伊吹 | 26 | 20 | 0 | 2 | [300 ms・定跡なし40局](nagi/results/final-ibuki-300.jsonl) と [1秒・定跡あり8局](nagi/results/final-ibuki-1000.jsonl) |
| 凪 対 暁 | 29 | 18 | 0 | 1 | [300 ms・定跡なし40局](nagi/results/final-akatsuki-300.jsonl) と [1秒・定跡あり8局](nagi/results/final-akatsuki-1000.jsonl) |
| 凪 対 疾風 | 26 | 21 | 0 | 1 | [300 ms・定跡なし40局](nagi/results/final-hayate-300.jsonl) と [1秒・定跡あり8局](nagi/results/final-hayate-1000.jsonl) |
| 凪 対 水面 | 7 | 1 | 0 | 0 | [300 ms・定跡なし8局](nagi/results/final-minamo-300.jsonl) |
| 凪 対 琥珀 | 8 | 0 | 0 | 0 | [300 ms・定跡なし8局](nagi/results/final-kohaku-300.jsonl) |
| 伊吹 対 暁 | 35 | 21 | 0 | 0 | [300 ms・定跡なし48局](ibuki/results/final-akatsuki-300.jsonl) と [1秒・定跡あり8局](ibuki/results/final-akatsuki-1000.jsonl) |
| 伊吹 対 疾風 | 30 | 25 | 1 | 0 | [300 ms・定跡なし48局](ibuki/results/final-hayate-300.jsonl) と [1秒・定跡あり8局](ibuki/results/final-hayate-1000.jsonl) |
| 伊吹 対 水面 | 5 | 1 | 2 | 0 | [300 ms・定跡なし8局](ibuki/results/final-minamo-300.jsonl) |
| 伊吹 対 琥珀 | 8 | 0 | 0 | 0 | [300 ms・定跡なし8局](ibuki/results/final-kohaku-300.jsonl) |
| 暁 対 疾風 | 24 | 23 | 1 | 0 | [300 ms・定跡なし40局](akatsuki/results/final-hayate-300.jsonl) と [1秒・定跡あり8局](akatsuki/results/final-hayate-1000.jsonl) |
| 暁 対 水面 | 15 | 1 | 0 | 0 | [300 ms・定跡なし16局](akatsuki/results/final-minamo-300.jsonl) |
| 暁 対 琥珀 | 8 | 0 | 0 | 0 | [300 ms・定跡なし8局](akatsuki/results/final-kohaku-300.jsonl) |
| 疾風 対 水面 | 27 | 1 | 0 | 0 | [300 ms・定跡なし24局](hayate/results/final-minamo-300ms.jsonl) と [1秒・定跡あり4局](hayate/results/final-minamo-1000ms.jsonl) |
| 疾風 対 琥珀 | 8 | 0 | 0 | 0 | [300 ms・定跡なし8局](hayate/results/final-kohaku-300ms.jsonl) |
| 水面 対 琥珀 | 63 | 1 | 0 | 0 | [300 ms・定跡なし48局](minamo/results/300ms-fresh.jsonl) と [1秒・定跡あり16局](minamo/results/1000ms-book.jsonl) |

霞の[提出試験](kasumi/results/README.md)では各1スレッド、置換表64 MiB、通信余裕130 ms、予測読みなし、開始手順以降256応答を上限としました。全10本に対して開始150〜161で各24局、1手235 ms、双方定跡なし。朔には340 msで定跡あり・なし各6局と650 ms定跡あり4局を追加。時間切れと反則はなく、23,254局面で独立審判と全合法手が一致しました。

鴇は各1スレッド、置換表64 MiB、通信余裕130 msで比較しました。表の数字は1手の上限（ms）で、有・無は双方の定跡設定です。新規138〜149の235 ms（水面と琥珀は138〜141）、上位3本と96・97の350 msで定跡あり・なし、朔と98〜101、凪と98・99の780 msで定跡あり。反則、時間切れ、千日手は0。凪戦で1局が256応答に達しました。[調整108局](toki/results/TRIALS.md)は除外しています。全45組1,324局は `python3 toki/tests/contest.py rank` で棋譜から再集計できます。

朔の比較は各1スレッド、置換表64 MiB、通信余裕120 ms。新規124〜135の240 ms定跡なし（水面・琥珀は124〜127）、上位5本と136・137の240 msおよび96・97の350 msで双方定跡あり・なし、凪と響には98・99の850 ms定跡ありを追加しました。時間切れ・反則・千日手は0。伊吹戦で1局が256応答に到達しました。[片側定跡16局](saku/results/README.md)と[調整76局](saku/results/TRIALS.md)は除外しています。

響の比較は各1スレッド、置換表64 MiB、通信余裕110 ms。表の数字は1手のミリ秒数で、「有」「無」は双方の定跡設定です。新規の開始112〜123で各24局、水面と琥珀はうち4組各8局。上位5本とは共通の開始96・97でも230 msと350 msで定跡の有無を切り替え、凪のみ開始98・99の1秒戦を追加しました。全220局で反則と千日手はなく、響の入玉宣言1、暁戦で256応答の手数上限1、伊吹と水面の時間切れが各1局。時間切れを含む2組の[追試](hibiki/results/README.md)は超過なく響の4勝で、順位に加えていません。[調整44局](hibiki/results/TRIALS.md)も除外しています。

澪の比較では双方1スレッド、置換表64 MiB、通信余裕100 ms。上位4本と各40局です。新規12局面は230 ms・定跡なしで先後交替。共通2局面は1手230 msと350 msで定跡の無効・有効を切り替え、各条件4局ずつ指しました。表の「230有」などはその時間と定跡の設定です。追加の水面と琥珀は新規局面のうち4組です。手数上限は開始手順以降256応答の未決着です。凪戦の時間切れを含む組は[低並列で再測定](mio/results/recheck.txt)し、超過なしで澪の2敗でした。追試と[調整戦24局](mio/results/TRIALS.md)は表から除外しました。

凪の比較は通常探索1スレッド、置換表64 MiB、通信余裕100 ms。調整戦116局は集計対象外です。[開始61の敗戦分析](nagi/results/DEFENSE.md)では、後手の42候補すべてを検証しました。

伊吹の過去の成績は[初回128局の成績](ibuki/results/README.md)に基づきます。双方とも1スレッド、置換表64 MiB、通信余裕100 ms。最大8局を並行し、時間切れは伊吹1局、相手4局でした。その5組だけを少ない並行数で先後とも再測定すると、[対暁](ibuki/results/recheck-akatsuki.jsonl)が3勝1敗、[対疾風](ibuki/results/recheck-hayate.jsonl)が5勝1敗で、超過はありませんでした。再測定10局と[調整112局](ibuki/results/TRIALS.md)は表に足していません。

[暁の検証](akatsuki/results/README.md) と [疾風の検証](hayate/results/README.md) は通信余裕100 ms、[水面の検証](minamo/results/README.md) は60 msです。各組で局面や測定時期が異なり、実時間での再測定では勝敗が変わり得ます。試作版の対局は含めていません。人間の段級位や一般的なレーティングは未測定です。

## ビルドとGUI登録

C++20対応コンパイラとmakeを用意します。テストにはPython 3の標準ライブラリを使います。リポジトリ直下で次を実行します。

```sh
make -j4
make test
```

ShogiHomeなどのUSIエンジン追加画面で、使いたいエンジンの実行ファイルを選びます。12版を別々に登録できます。

| 表示名 | ルートからの実行ファイル |
|---|---|
| Saku 1.1 | `saku-1.1/Saku` |
| Saku 1.0 | `saku/Saku` |
| Nagi 1.0 | `nagi/Nagi` |
| Hibiki 1.0 | `hibiki/Hibiki` |
| Ibuki 1.0 | `ibuki/Ibuki` |
| Akatsuki 1.0 | `akatsuki/Akatsuki` |
| Mio 1.0 | `mio/Mio` |
| Hayate 1.0 | `hayate/Hayate` |
| Toki 1.0 | `toki/Toki` |
| Kasumi 1.0 | `kasumi/Kasumi` |
| Minamo 1.0 | `minamo/Minamo` |
| Kohaku 1.0 | `kohaku/Kohaku` |

霞はApple Silicon搭載Macで `make -C kasumi dist` を実行すると `kasumi/build/Kasumi-1.0-macOS-arm64.zip` を作成できます。空のフォルダで展開し、Kasumi を指定します。[霞の導入](kasumi/README.md) ・ [学習の再現](kasumi/tools/README.md)

Apple Silicon搭載Macでは `make -C toki dist` で `toki/build/Toki-1.0-macOS-arm64.zip` を作成できます。展開した Toki は定跡と係数を内蔵しています。[鴇の導入](toki/README.md) ・ [自己対局と学習](toki/tools/README.md)

Apple Silicon搭載Macでは `make -C saku dist` で `saku/build/Saku-1.0-macOS-arm64.zip` を作成できます。展開した Saku 単体で動作します。[朔の導入](saku/README.md) ・ [学習の再現](saku/tools/README.md)

Apple Silicon搭載Macでは `make -C hibiki dist` で `hibiki/build/Hibiki-1.0-macOS-arm64.zip` を作成できます。展開した Hibiki に定跡と係数を内蔵しています。[響の導入とUSI設定](hibiki/README.md) ・ [学習の再現](hibiki/tools/README.md)

澪は `make -C mio dist` で `mio/build/Mio-1.0-macOS-arm64.zip` を作成します。展開した Mio 単体で動作します。[澪の導入](mio/README.md) ・ [自己対局と学習](mio/tools/README.md)

凪の配布ファイルは `nagi/build/Nagi-1.0-macOS-arm64.zip` で、`make -C nagi dist` から作成できます。展開後の実行ファイルに定跡と係数を内蔵しています。[凪の導入](nagi/README.md) と [自己対局・学習](nagi/tools/README.md) を参照してください。

伊吹は `ibuki/build/Ibuki-1.0-macOS-arm64.zip` を展開するか、上記のコマンドでビルドしてください。定跡と係数は内蔵しており、実行時に学習用ファイルは不要です。[伊吹の起動方法](ibuki/README.md) と [自己対局と学習の再現](ibuki/tools/README.md) を参照してください。

暁の配布用ZIPは `akatsuki/build/Akatsuki-1.0-macOS-arm64.zip`。展開後は実行ファイル1個で動作します。バイナリとZIPはGit管理外です。[暁の起動・再ビルド方法](akatsuki/README.md)、[補正学習の再現](akatsuki/tools/README.md)、[暁からの引き継ぎ](akatsuki/HANDOFF.md) を参照してください。
