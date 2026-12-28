# 将棋AI

C++で開発したUSIエンジン4本を収録しています。今回の直接対局では **暁（Akatsuki）1.0** が疾風に24勝23敗、千日手1局で暫定1位です。先後とも勝った開始局面は双方5組ずつで、1勝差から安定した棋力差までは判断できません。

## 実測による暫定順位

提出版同士の直接対局の勝ち越しで並べています。開発日は各エンジンの最初の実装コミットの日付です。

| 順位 | エンジン | 開発日 | 開発モデル | 推論設定 | 主な特徴と技術資料 |
|---:|---|---|---|---|---|
| 1 | [暁 Akatsuki 1.0](akatsuki/README.md) | 2026-12-28 | Codex（GPT-6ベース） | 未確認 | [筋ごとのビット配置、2世代の自己対局、戦力別の玉周辺評価](akatsuki/DESIGN.md) |
| 2 | [疾風 Hayate 1.0](hayate/README.md) | 2026-12-27 | GPT-6.3 Astra（開発時指定） | Max | [自己対局12,000局での評価補正、応手履歴と証明数探索](hayate/DESIGN.md) |
| 3 | [水面 Minamo 1.0](minamo/README.md) | 2026-12-26 | 未確認 | Max | [ビットボード、深さ優先証明数探索、利きの重なり](minamo/DESIGN.md) |
| 4 | [琥珀 Kohaku 1.0](kohaku/README.md) | 2026-12-26 | 未確認 | Ultra | [玉からの射線、反復深化、手作業による評価](kohaku/DESIGN.md) |

暁は今回の実行環境で確認できたモデル系列を記載しました。疾風の指定は[開発記録](hayate/README.md)、従来の3本の推論設定はコミット `d605f8e` の記録に基づきます。未確認の欄は名称やディレクトリから推定していません。

### 直接対局と全棋譜

各欄は左側のエンジンから見た成績です。全対戦で同じ開始手順を使い、先後を入れ替えました。各局面で1手の上限と通信余裕を双方で揃えています。

| 対戦 | 勝 | 敗 | 千日手 | 対局条件と記録 |
|---|---:|---:|---:|---|
| 暁 対 疾風 | 24 | 23 | 1 | [300 ms・定跡なし40局](akatsuki/results/final-hayate-300.jsonl) と [1秒・定跡あり8局](akatsuki/results/final-hayate-1000.jsonl) |
| 暁 対 水面 | 15 | 1 | 0 | [300 ms・定跡なし16局](akatsuki/results/final-minamo-300.jsonl) |
| 暁 対 琥珀 | 8 | 0 | 0 | [300 ms・定跡なし8局](akatsuki/results/final-kohaku-300.jsonl) |
| 疾風 対 水面 | 27 | 1 | 0 | [300 ms・定跡なし24局](hayate/results/final-minamo-300ms.jsonl) と [1秒・定跡あり4局](hayate/results/final-minamo-1000ms.jsonl) |
| 疾風 対 琥珀 | 8 | 0 | 0 | [300 ms・定跡なし8局](hayate/results/final-kohaku-300ms.jsonl) |
| 水面 対 琥珀 | 63 | 1 | 0 | [300 ms・定跡なし48局](minamo/results/300ms-fresh.jsonl) と [1秒・定跡あり16局](minamo/results/1000ms-book.jsonl) |

[暁の検証](akatsuki/results/README.md) と [疾風の検証](hayate/results/README.md) は通信余裕100 ms、[水面の検証](minamo/results/README.md) は60 msです。各組で局面や測定時期が異なり、実時間での再測定では勝敗が変わり得ます。試作版の対局は含めていません。人間の段級位や一般的なレーティングは未測定です。

## ビルドとGUI登録

C++20対応コンパイラとmakeを用意します。テストにはPython 3の標準ライブラリを使います。リポジトリ直下で次を実行します。

```sh
make -j4
make test
```

ShogiHomeなどのUSIエンジン追加画面で、使いたいエンジンの実行ファイルを選びます。4本とも別々に登録できます。

| 表示名 | ルートからの実行ファイル |
|---|---|
| Akatsuki 1.0 | `akatsuki/Akatsuki` |
| Hayate 1.0 | `hayate/Hayate` |
| Minamo 1.0 | `minamo/Minamo` |
| Kohaku 1.0 | `kohaku/Kohaku` |

今回の作業環境はApple Silicon搭載Macです。暁の配布用ZIPは `akatsuki/build/Akatsuki-1.0-macOS-arm64.zip`。展開後は実行ファイル1個で動作します。バイナリとZIPはGit管理外です。[暁の起動・再ビルド方法](akatsuki/README.md)、[補正学習の再現](akatsuki/tools/README.md)、[次回への引き継ぎ](akatsuki/HANDOFF.md) を参照してください。
