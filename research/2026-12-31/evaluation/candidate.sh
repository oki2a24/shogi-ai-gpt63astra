#!/bin/sh
# 開発対局用のBを新しい場所へ作る。提出版のソース・係数・実行ファイルは変更しない。
set -eu
here=$(cd "$(dirname "$0")" && pwd)
src="$here/../../../saku/src"
out=$1
(cd "$here" && echo '88ee6814814ffd7e91fb2e44e526963c258886ff29d98ff8b03294adc47d0a7b  deep.inc' | shasum -a 256 -c -)
mkdir "$out"
cp "$src"/*.hpp "$src/openings.inc" "$out/"
cp "$here/deep.inc" "$out/patterns.inc"
sed 's/id name Saku 1.0/id name Saku experiment B/' "$src/saku.cpp" > "$out/saku.cpp"
c++ -O3 -std=c++20 -I"$out" -Wall -Wextra -pthread "$out/saku.cpp" -o "$out/Saku-B"
