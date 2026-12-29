# 将棋AI

C++で開発したUSI将棋エンジン7本を収録しています。直接対局による暫定首位は **凪（Nagi）1.0** です。

2026年12月29日に追加した **澪（Mio）1.0** は、凪に9勝30敗・手数上限1局、伊吹に13勝26敗・手数上限1局、暁に14勝26敗、疾風に23勝17敗で暫定4位です。水面・琥珀戦を含む提出版176局では73勝101敗・手数上限2局でした。反則と千日手はなく、時間切れ1敗を含みます。

[澪の検証条件と全棋譜](mio/results/README.md) ・ [次回への引き継ぎ](mio/HANDOFF.md) ・ [前回の凪の記録](nagi/results/README.md)

## 実測による暫定順位

提出版同士の直接対局の勝ち越しで並べています。開発日は各エンジンの最初の実装コミットの日付です。

| 順位 | エンジン | 開発日 | 開発モデル | 推論設定 | 主な特徴と技術資料 |
|---:|---|---|---|---|---|
| 1 | [凪 Nagi 1.0](nagi/README.md) | 2026-12-29 | Codex（GPT-6ベース） | 未確認 | [2世代3万局、守備の連携・持駒別の退路、静止探索の入口で移動と駒打ちの詰みを確認](nagi/DESIGN.md) |
| 2 | [伊吹 Ibuki 1.0](ibuki/README.md) | 2026-12-28 | Codex（GPT-6ベース） | 未確認 | [自己対局24,000局、歩形と両玉ごとの対局中の評価補正、駒打ちの一手詰め](ibuki/DESIGN.md) |
| 3 | [暁 Akatsuki 1.0](akatsuki/README.md) | 2026-12-28 | Codex（GPT-6ベース） | 未確認 | [筋ごとのビット配置、2世代の自己対局、戦力別の玉周辺評価](akatsuki/DESIGN.md) |
| 4 | [澪 Mio 1.0](mio/README.md) | 2026-12-29 | Codex（GPT-6ベース） | 未確認 | [2世代2万局、駒打ちの王手地点と退路、玉の周囲の駒と利き、詰み証明後の短縮](mio/DESIGN.md) |
| 5 | [疾風 Hayate 1.0](hayate/README.md) | 2026-12-27 | GPT-6.3 Astra（開発時指定） | Max | [自己対局12,000局での評価補正、応手履歴と証明数探索](hayate/DESIGN.md) |
| 6 | [水面 Minamo 1.0](minamo/README.md) | 2026-12-26 | 未確認 | Max | [ビットボード、深さ優先証明数探索、利きの重なり](minamo/DESIGN.md) |
| 7 | [琥珀 Kohaku 1.0](kohaku/README.md) | 2026-12-26 | 未確認 | Ultra | [玉からの射線、反復深化、手作業による評価](kohaku/DESIGN.md) |

澪・凪・伊吹・暁はそれぞれの開発時に確認できたモデル系列を記載しました。疾風の指定は[開発記録](hayate/README.md)、従来の3本の推論設定はコミット `d605f8e` の記録に基づきます。未確認の欄は名称やディレクトリから推定していません。

### 直接対局と全棋譜

各欄は左側のエンジンから見た成績です。対局の各組で同じ開始手順を使い、先後を入れ替えました。各局面で1手の上限と通信余裕を双方で揃えています。

| 対戦 | 勝 | 敗 | 千日手 | 手数上限 | 対局条件と記録 |
|---|---:|---:|---:|---:|---|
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

ShogiHomeなどのUSIエンジン追加画面で、使いたいエンジンの実行ファイルを選びます。7本とも別々に登録できます。

| 表示名 | ルートからの実行ファイル |
|---|---|
| Nagi 1.0 | `nagi/Nagi` |
| Ibuki 1.0 | `ibuki/Ibuki` |
| Akatsuki 1.0 | `akatsuki/Akatsuki` |
| Mio 1.0 | `mio/Mio` |
| Hayate 1.0 | `hayate/Hayate` |
| Minamo 1.0 | `minamo/Minamo` |
| Kohaku 1.0 | `kohaku/Kohaku` |

今回の作業環境はApple Silicon搭載Macです。澪は `make -C mio dist` で `mio/build/Mio-1.0-macOS-arm64.zip` を作成します。展開した Mio 単体で動作します。[澪の導入](mio/README.md) ・ [自己対局と学習](mio/tools/README.md)

凪の配布ファイルは `nagi/build/Nagi-1.0-macOS-arm64.zip` で、`make -C nagi dist` から作成できます。展開後の実行ファイルに定跡と係数を内蔵しています。[凪の導入](nagi/README.md) と [自己対局・学習](nagi/tools/README.md) を参照してください。

伊吹は `ibuki/build/Ibuki-1.0-macOS-arm64.zip` を展開するか、上記のコマンドでビルドしてください。定跡と係数は内蔵しており、実行時に学習用ファイルは不要です。[伊吹の起動方法](ibuki/README.md) と [自己対局と学習の再現](ibuki/tools/README.md) を参照してください。

暁の配布用ZIPは `akatsuki/build/Akatsuki-1.0-macOS-arm64.zip`。展開後は実行ファイル1個で動作します。バイナリとZIPはGit管理外です。[暁の起動・再ビルド方法](akatsuki/README.md)、[補正学習の再現](akatsuki/tools/README.md)、[暁からの引き継ぎ](akatsuki/HANDOFF.md) を参照してください。
