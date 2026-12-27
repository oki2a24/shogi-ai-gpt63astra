#include "value.hpp"
#include <cassert>
#include <iostream>
using namespace dawn;

int main() {
    // why: 同じ陣形の先後を入れ替えたとき評価が一方へ偏らないようにする。
    assert(value(read(Start))==value(read("lnsgkgsnl/1r5b1/ppppppppp/9/9/9/PPPPPPPPP/1B5R1/LNSGKGSNL w - 1")));
    auto base=read("8k/9/9/9/9/9/9/9/K8 b - 1");
    // why: 持駒を打てる価値と相手に渡す価値をともに考慮する。
    assert(value(read("8k/9/9/9/9/9/9/9/K8 b R 1"))>value(base)+700);
    assert(value(read("8k/9/9/9/9/9/9/9/K8 b b 1"))<value(base)-600);
    assert(exchange(Dragon)>exchange(Rook) && exchange(Tokin)<exchange(Gold));
    // why: 玉の近くの守備と敵陣の龍の働きを評価で区別する。
    assert(value(read("8k/9/9/9/9/9/9/1G7/K8 b - 1"))>
           value(read("8k/9/9/9/9/9/9/7G1/K8 b - 1")));
    assert(value(read("8k/9/5+R3/9/9/9/9/9/K8 b - 1"))>
           value(read("8k/9/9/9/9/9/5+R3/9/K8 b - 1")));
    // why: 疾風の敗戦に現れた桂の打ち込み地点を押さえる意味を検査する。
    auto exposure=[](const std::string &body) {
        return value(read(body+" b - 1"))-value(read(body+" b n 1"));
    };
    assert(exposure("8k/9/9/9/9/9/9/9/K8")>exposure("8k/9/9/9/9/9/1P7/9/K8"));
    std::cout<<"評価の対称性・持駒・守備・桂打ち OK\n";
}
