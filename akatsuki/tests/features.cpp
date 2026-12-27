#include "features.hpp"
#include "value.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>
using namespace dawn;

int main() {
    // why: 特徴の並びや先後の符号が学習器と実戦で食い違うと、検証時の改善を再現できない。
    std::mt19937 rng(2001);
    Board b=read(Start);
    for (int i=0;i<1200;i++) {
        std::vector<int16_t> features;
        int base=extract(b,features),sum=0;
        assert(features.size()>=20 && features.size()<240);
        for (auto f:features) {
            assert(f && std::abs(f)<FeatureCount);
            sum+=f>0?weights[f]:-weights[-f];
        }
        assert(value(b)==std::clamp(base+sum,-25000,25000));
        List l; generate(b,l);
        b=l.size&&i%200!=199?play(b,l.moves[rng()%l.size]):read(Start);
    }
    std::cout<<"1200局面で学習特徴と実戦の評価が一致\n";
}
