# 将棋AI

C++で開発したUSI将棋エンジン5本を収録しています。今回の暫定首位は **伊吹（Ibuki）1.0** です。新しい28の開始局面で先後を交代し、暁に35勝21敗、疾風に30勝25敗1千日手でした。

300ミリ秒・定跡なしでは両方に勝ち越し、1秒・定跡ありでは暁に6勝2敗、疾風に3勝4敗1千日手でした。時間切れを含む組を先後とも集計から外すと、両条件の合計は暁に33勝19敗、疾風に25勝24敗1千日手です。特に疾風との棋力差は追加検証が必要です。[条件別の結果と再測定](ibuki/results/README.md) ・ [次回への引き継ぎ](ibuki/HANDOFF.md)

## 実測による暫定順位

提出版同士の直接対局の勝ち越しで並べています。開発日は各エンジンの最初の実装コミットの日付です。

| 順位 | エンジン | 開発日 | 開発モデル | 推論設定 | 主な特徴と技術資料 |
|---:|---|---|---|---|---|
| 1 | [伊吹 Ibuki 1.0](ibuki/README.md) | 2026-12-28 | Codex（GPT-6ベース） | 未確認 | [自己対局24,000局、歩形と両玉ごとの対局中の評価補正、駒打ちの一手詰め](ibuki/DESIGN.md) |
| 2 | [暁 Akatsuki 1.0](akatsuki/README.md) | 2026-12-28 | Codex（GPT-6ベース） | 未確認 | [筋ごとのビット配置、2世代の自己対局、戦力別の玉周辺評価](akatsuki/DESIGN.md) |
| 3 | [疾風 Hayate 1.0](hayate/README.md) | 2026-12-27 | GPT-6.3 Astra（開発時指定） | Max | [自己対局12,000局での評価補正、応手履歴と証明数探索](hayate/DESIGN.md) |
| 4 | [水面 Minamo 1.0](minamo/README.md) | 2026-12-26 | 未確認 | Max | [ビットボード、深さ優先証明数探索、利きの重なり](minamo/DESIGN.md) |
| 5 | [琥珀 Kohaku 1.0](kohaku/README.md) | 2026-12-26 | 未確認 | Ultra | [玉からの射線、反復深化、手作業による評価](kohaku/DESIGN.md) |

伊吹と暁はそれぞれの開発時に確認できたモデル系列を記載しました。疾風の指定は[開発記録](hayate/README.md)、従来の3本の推論設定はコミット `d605f8e` の記録に基づきます。未確認の欄は名称やディレクトリから推定していません。

### 直接対局と全棋譜

各欄は左側のエンジンから見た成績です。全対戦で同じ開始手順を使い、先後を入れ替えました。各局面で1手の上限と通信余裕を双方で揃えています。

| 対戦 | 勝 | 敗 | 千日手 | 対局条件と記録 |
|---|---:|---:|---:|---|
| 伊吹 対 暁 | 35 | 21 | 0 | [300 ms・定跡なし48局](ibuki/results/final-akatsuki-300.jsonl) と [1秒・定跡あり8局](ibuki/results/final-akatsuki-1000.jsonl) |
| 伊吹 対 疾風 | 30 | 25 | 1 | [300 ms・定跡なし48局](ibuki/results/final-hayate-300.jsonl) と [1秒・定跡あり8局](ibuki/results/final-hayate-1000.jsonl) |
| 伊吹 対 水面 | 5 | 1 | 2 | [300 ms・定跡なし8局](ibuki/results/final-minamo-300.jsonl) |
| 伊吹 対 琥珀 | 8 | 0 | 0 | [300 ms・定跡なし8局](ibuki/results/final-kohaku-300.jsonl) |
| 暁 対 疾風 | 24 | 23 | 1 | [300 ms・定跡なし40局](akatsuki/results/final-hayate-300.jsonl) と [1秒・定跡あり8局](akatsuki/results/final-hayate-1000.jsonl) |
| 暁 対 水面 | 15 | 1 | 0 | [300 ms・定跡なし16局](akatsuki/results/final-minamo-300.jsonl) |
| 暁 対 琥珀 | 8 | 0 | 0 | [300 ms・定跡なし8局](akatsuki/results/final-kohaku-300.jsonl) |
| 疾風 対 水面 | 27 | 1 | 0 | [300 ms・定跡なし24局](hayate/results/final-minamo-300ms.jsonl) と [1秒・定跡あり4局](hayate/results/final-minamo-1000ms.jsonl) |
| 疾風 対 琥珀 | 8 | 0 | 0 | [300 ms・定跡なし8局](hayate/results/final-kohaku-300ms.jsonl) |
| 水面 対 琥珀 | 63 | 1 | 0 | [300 ms・定跡なし48局](minamo/results/300ms-fresh.jsonl) と [1秒・定跡あり16局](minamo/results/1000ms-book.jsonl) |

伊吹の順位は[初回128局の成績](ibuki/results/README.md)に基づきます。双方とも1スレッド、置換表64 MiB、通信余裕100 ms。最大8局を並行し、時間切れは伊吹1局、相手4局でした。その5組だけを少ない並行数で先後とも再測定すると、[対暁](ibuki/results/recheck-akatsuki.jsonl)が3勝1敗、[対疾風](ibuki/results/recheck-hayate.jsonl)が5勝1敗で、超過はありませんでした。再測定10局と[調整112局](ibuki/results/TRIALS.md)は表に足していません。

[暁の検証](akatsuki/results/README.md) と [疾風の検証](hayate/results/README.md) は通信余裕100 ms、[水面の検証](minamo/results/README.md) は60 msです。各組で局面や測定時期が異なり、実時間での再測定では勝敗が変わり得ます。試作版の対局は含めていません。人間の段級位や一般的なレーティングは未測定です。

## ビルドとGUI登録

C++20対応コンパイラとmakeを用意します。テストにはPython 3の標準ライブラリを使います。リポジトリ直下で次を実行します。

```sh
make -j4
make test
```

ShogiHomeなどのUSIエンジン追加画面で、使いたいエンジンの実行ファイルを選びます。5本とも別々に登録できます。

| 表示名 | ルートからの実行ファイル |
|---|---|
| Ibuki 1.0 | `ibuki/Ibuki` |
| Akatsuki 1.0 | `akatsuki/Akatsuki` |
| Hayate 1.0 | `hayate/Hayate` |
| Minamo 1.0 | `minamo/Minamo` |
| Kohaku 1.0 | `kohaku/Kohaku` |

今回の作業環境はApple Silicon搭載Macです。伊吹は `ibuki/build/Ibuki-1.0-macOS-arm64.zip` を展開するか、上記のコマンドでビルドしてください。定跡と係数は内蔵しており、実行時に学習用ファイルは不要です。[伊吹の起動方法](ibuki/README.md) と [自己対局と学習の再現](ibuki/tools/README.md) を参照してください。

暁の配布用ZIPは `akatsuki/build/Akatsuki-1.0-macOS-arm64.zip`。展開後は実行ファイル1個で動作します。バイナリとZIPはGit管理外です。[暁の起動・再ビルド方法](akatsuki/README.md)、[補正学習の再現](akatsuki/tools/README.md)、[暁からの引き継ぎ](akatsuki/HANDOFF.md) を参照してください。
