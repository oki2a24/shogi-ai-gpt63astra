#include "eval.hpp"
#include <cassert>
#include <iostream>
using namespace ibuki;
int main(){
    // why: 視点の反転で損得が変わると後手に偏る。
    Board a=parse("8k/9/9/9/4P4/9/9/9/K8 b R 1");
    Board b=parse("8k/9/9/9/4p4/9/9/9/K8 w r 1");
    assert(evaluate(a)==evaluate(b));
    assert(evaluate(a)>600);
    assert(evaluate(a)>evaluate(parse("8k/9/9/9/4P4/9/9/9/K8 b - 1")));
    // why: 同じ金銀でも自玉を守る働きと、孤立した駒を区別したい。
    assert(evaluate(parse("8k/9/9/9/9/9/9/1G7/K8 b r 1"))>
           evaluate(parse("8k/9/9/9/9/9/9/4G4/K8 b r 1")));
    // why: 玉周囲の安全な金打ちが増える局面では危険度が増す。
    assert(evaluate(parse("8k/9/9/9/9/9/9/9/K8 b g 1"))<
           evaluate(parse("8k/9/9/9/9/9/9/9/K8 b p 1")));
    std::cout<<"評価の視点・守備・持駒 OK\n";
}
