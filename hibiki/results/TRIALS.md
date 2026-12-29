# 響の調整記録

2026年12月29日。提出成績に入れない調整44局。候補の選定では対数損失だけでなく、凪に対する実時間の対局を重視した。[学習の再現](../tools/README.md)

| 候補と学習ログ | 使用した対局数（検証分を含む） | 共通検証の対数損失 | 別1,000局 | 凪との先手／後手 |
|---|---:|---:|---:|---|
| 固定点 | 0 | 0.5941073 | 0.5924331 | 未測定 |
| [A](train-a.txt) | 10,000 | 0.5606391 | 0.5559199 | [1勝5敗／3勝3敗](trial-a.jsonl) |
| [B](train-b.txt) | 18,000 | 0.5577411 | 0.5532082 | 未測定 |
| [C](train-c.txt) | 26,000 | 0.5563865 | 0.5468341 | [6勝2敗／3勝4敗1千日手](trial-c.jsonl) |
| [D](train-d.txt) | 26,000 | 0.5562604 | 0.5465835 | [4勝4敗／2勝6敗](trial-d.jsonl) |

共通検証は局番号0〜25999の末尾0の[198,201局面](validation.txt)。D は特徴数が異なるため同じ局面の結果を学習ログ最終行から読んだ。[最後の76,913局面](holdout.txt) と [Dの同条件](holdout-d.txt) は局番号26000〜26999。A は12周、勝敗比率0.76、B〜D は14周、0.79。後続局面比率はいずれも0.40。

D は [実験用差分](../tools/shape.patch) で金銀の支え、正面と側背の利き、侵入駒などを15,100次元から20,500次元へ追加した。[金銀の形の試験](../tests/shape.cc) はこの版専用。予測損失が最小でも、同じ8組で C の9勝6敗1千日手に対し D は6勝10敗。実戦での利点を確認できず C を選んだ。個々の追加項目の因果や有意差までは分からない。

## 対局方法

凪と各1スレッド、置換表64 MiB、定跡なし、190 ms、通信余裕95 ms、上限256応答。A は開始100〜105で3局並行、C と D は100〜107でそれぞれ4局並行。A は第2世代生成と、C と D は一部の対局同士や計測と重なる。過去の負け局面を含む。A と他版では開始集合も異なる。違反、時間切れ、手数上限なし。[Aの再生](audit-a.txt) ・ [CとDの再生](audit-cd.txt) ・ [Aと凪のSHA-256](trial-sha256.txt) ・ [C](trial-c.sha) ・ [D](trial-d.sha)

A は c072122、C は 4249a1a の本体。D の再現は C の別ディレクトリで次を実行する。入力 trainset は early 全体と late の先頭8,000行を連結する。C、D は比較時の出力名が build/C、build/D。macOS では異なる出力名で署名領域などが変わる。

```sh
patch -p0 <tools/shape.patch
make build/shape build/train
build/shape
build/train 14 0.79 0.40 <build/trainset >build/d.inc
cp build/d.inc src/coeff.inc
c++ -std=c++20 -O3 -Wall -Wextra -pthread src/main.cc -o build/D
python3 tests/arena.py play build/D ../nagi/Nagi --pairs 8 --offset 100 --ms 190 --overhead 95 --workers 4 --no-book
```

## 高速化の採否

A の [負荷下の参考値](bench-a.txt) と C の速度を直接比較していない。C の変更前後（4249a1a と 9401dfa）をそれぞれ `make build/bench` し、別名で保存。`python3 ../ibuki/tests/bench.py 220000 build/before build/after` で同じ8局面を交互に3周した。[速度比較](speed.txt) の実時間中央値は毎秒1,333,873から1,551,067節点（約16.3%増）。全測定で節点数、深さ、評価値、主変化が一致。空盤の逆向きの利きと開き王手の遮蔽で子局面を作る前に枝刈りし、子の置換表を先読みする組み合わせを採用した。
