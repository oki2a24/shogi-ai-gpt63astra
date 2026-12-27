#include "rules.hpp"
#include <cassert>
#include <random>
#include <iostream>
using namespace dawn;

int main() {
    // why: 枝刈りの前に王手の可能性を除外する処理で、開き王手と成りの王手を失わない。
    Board b=read(Start);
    std::mt19937 rng(90623);
    int checks=0;
    for (int i=0;i<3000;i++) {
        List l; generate(b,l);
        for (Move m:l) if (play(b,m).check) {
            assert(mayCheck(b,m));
            ++checks;
        }
        b=l.size&&i%250!=249?play(b,l.moves[rng()%l.size]):read(Start);
    }
    std::cout<<checks<<"王手の候補漏れなし\n";
}
