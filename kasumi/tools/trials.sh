#!/bin/sh
# 調整戦で使ったソースを別のディレクトリに再構成する。
set -eu
here=$PWD
root=${ROOT:-$(cd .. && pwd)}
mkdir -p build
work=$(mktemp -d "$here/build/versions.XXXXXX")
for tag in base firstAI prune history speed see second contextAI scaledAI attack thirdAI eff mixAI; do
    commit=7ccd391
    model=first
    case "$tag" in
        base) commit=027ccc7; model= ;;
        firstAI) commit=738345a ;;
        thirdAI) commit=d1040c8; model=third ;;
        eff) commit=d1040c8 ;;
        mixAI) commit=d1040c8; model=mix ;;
        second) model=second ;;
        contextAI) model=context ;;
        scaledAI) model=scaled ;;
    esac
    git -C "$root" archive "$commit" kasumi/src | tar -x -C "$work"
    cd "$work/kasumi"
    case "$tag" in
        prune|history|speed|attack|eff) patch -s src/search.hpp < "$here/results/$tag.patch" ;;
        contextAI) patch -s src/eval.hpp < "$here/results/context.patch" ;;
    esac
    if [ "$tag" = prune ]; then
        git -C "$root" show 738345a:kasumi/src/eval.hpp >src/eval.hpp
    fi
    if [ -n "$model" ]; then
        cp "$here/src/$model.inc" src/
        c++ -DKASUMI_MODEL="\"$model.inc\"" -std=c++17 -O3 -pthread src/main.cpp -o "$work/$tag"
    else
        c++ -std=c++17 -O3 -Wall -Wextra -pthread src/main.cpp -o Kasumi
        cp Kasumi "$work/$tag"
    fi
    cd "$here"
    echo "$tag $(shasum -a 256 "$work/$tag" | cut -d' ' -f1)"
done
cd "$work"
sed 's|  build/|  |' "$here/results/tune.sha" | shasum -a 256 -c -
