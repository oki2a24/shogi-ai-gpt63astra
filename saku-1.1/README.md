# 朔（Saku）1.1

朔1.0の通常探索で、静的評価だけで探索を打ち切る余裕を深さ当たり108から132に広げた。評価係数と定跡は同一。[第12回の棋譜・試験条件](../research/cycles/012/README.md)で旧版に204勝164敗16分。全相手での順位は未確定。

リポジトリ直下で実行する。旧版ソースから版別の src を生成するため、変更点は[Makefile](Makefile)にある。生成先を直接編集しない。

```sh
make -C saku-1.1 test
make -C saku-1.1 dist
(cd saku-1.1 && shasum -a 256 -c ../research/cycles/012/b/SHA256SUMS)
```

ShogiHomeのエンジン追加で `saku-1.1/Saku` を選ぶ。旧版は `saku/Saku` のまま併用できる。Apple Silicon Mac用のローカルZIPは `saku-1.1/build/Saku-1.1-macOS-arm64.zip`。旧版と同名の実行ファイルなので別フォルダに展開する。設定は[旧版](../saku/README.md)と共通。識別値の照合は登録時と同じビルド環境を想定する。
