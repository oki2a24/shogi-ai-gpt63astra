#!/bin/sh
# why: 盤外の参照や手順配列の越境は、通常の対局が完了しても見逃しうる。
set -eu
mkdir -p build
for unit in law score read possible bench; do
    "${CXX:-c++}" -std=c++20 -O1 -g -Isrc -pthread -fno-omit-frame-pointer \
        -fsanitize=address,undefined -fno-sanitize-recover=all "tests/$unit.cc" -o "build/check-$unit"
    if test "$unit" = bench; then
        build/check-bench 25000 <tests/positions.txt
    else
        "build/check-$unit"
    fi
done
