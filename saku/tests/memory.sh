#!/bin/sh
# why: 深い対局で配列の越境や未定義の演算が見過ごされないようにする。
set -eu
mkdir -p build
for unit in spec search eval checks measure; do
    "${CXX:-c++}" -O1 -g -std=c++20 -pthread -Isrc -fsanitize=address,undefined \
        -fno-sanitize-recover=all -fno-omit-frame-pointer "tests/$unit.cpp" -o "build/safe-$unit"
    if test "$unit" = measure; then
        build/safe-measure 30000 <tests/starts.txt
    else
        "build/safe-$unit"
    fi
done
