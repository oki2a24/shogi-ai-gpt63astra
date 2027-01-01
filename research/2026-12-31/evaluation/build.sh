#!/bin/sh
# 学習器だけを作業先へ複製し、初期係数を固定する。
set -eu
here=$(cd "$(dirname "$0")" && pwd)
saku="$here/../../../saku"
work=$1
test ! -e "$work/fit"
test ! -e "$work/fit.cpp"
(cd "$saku" && grep 'src/patterns.inc$' results/relearn.sha | shasum -a 256 -c -)
cp "$saku/tools/fit.cpp" "$work/fit.cpp"
(cd "$work" && patch -s -p0 -F 0 < "$here/fit.patch")
c++ -std=c++20 -O3 -Wall -Wextra -pthread -I"$saku/src" "$work/fit.cpp" -o "$work/fit"
