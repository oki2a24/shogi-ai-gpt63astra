#!/bin/sh
# 元の朔には書き込まず、新規の作業先に計測用2本と対局用1本を作る。
set -eu
here=$(cd "$(dirname "$0")" && pwd)
src="$here/../../../saku/src"
out=$1
mkdir "$out/src"
cp "$src"/*.hpp "$src"/*.inc "$here"/order.hpp "$here"/order.inc "$out/src/"
(cd "$out/src" && patch -s -F 0 -p0 < "$here/engine.patch")
sed 's/id name Saku 1.0/id name Saku experiment A/' "$src/saku.cpp" > "$out/src/saku.cpp"
compile_order() {
    c++ -std=c++20 -O3 -Wall -Wextra -pthread -I"$out/src" "$@"
}
compile_order "$here/check.cpp" -o "$out/check"
compile_order -DORDER_MEASURE "$here/measure.cpp" -o "$out/off"
compile_order -DORDER_MEASURE -DORDER_ON "$here/measure.cpp" -o "$out/on"
compile_order -DORDER_ON "$out/src/saku.cpp" -o "$out/Saku-A"
