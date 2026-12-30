#!/bin/sh
set -eu
for i in 0 1 2 3 4 5 6 7; do
    first=$(($1 + i * $2))
    build/games "$first" "$((first + $2))" "$3" ${4:+"$4"} > "build/g$1-$i" &
done
wait
cat build/g"$1"-? > build/data"$1"
wc -l build/data"$1"
