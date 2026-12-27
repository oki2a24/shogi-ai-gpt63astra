#include "mate.hpp"
#include <cassert>
#include <iostream>
using namespace dawn;

void verify(const std::string &s,int n) {
    // why: 攻め方は全手が王手で、最終局面では合駒を含めて逃げがない必要がある。
    Board b=read(s);
    auto proof=solve(b,{},{});
    assert(proof.verdict==Verdict::Mate);
    std::cout<<n<<"手詰め "<<proof.line.size()<<"手 "<<proof.nodes<<"節点\n";
    assert(int(proof.line.size())==n);
    int attacker=b.turn;
    for (auto m:proof.line) {
        assert(findMove(b,notation(m))==m);
        b=play(b,m);
        if (b.turn!=attacker) assert(b.check);
    }
    List l;
    generate(b,l);
    assert(!l.size && b.check);
}

int main() {
    // why: 先後の向きや玉が省略された詰将棋で王手と回避の判定を誤らない。
    verify("7lk/7p1/7S1/9/9/9/9/9/9 b GP 1",1);
    verify("8k/9/9/9/9/9/1s7/1P7/KL7 w gp 1",1);
    verify("3lkl3/3p1p3/4b4/3NR4/9/9/9/9/K8 b l 1",3);
    verify("7l1/6ppk/9/9/9/9/9/7R1/K8 b GS 1",7);
    verify("8k/1r7/9/9/9/9/9/KPP6/1L7 w gs 1",7);
    // why: 打ち歩詰め、王手なし、未探索を詰みとして報告しない。
    assert(solve(read(Start),{},{}).verdict==Verdict::Escape);
    auto b=read("7lk/7p1/7S1/9/9/9/9/9/9 b P 1");
    assert(solve(b,{},{}).verdict!=Verdict::Mate);
    assert(solve(b,{},[]{return true;}).verdict==Verdict::Unknown);
    assert(solve(read("7l1/6ppk/9/9/9/9/9/7R1/K8 b GS 1"),{},{},2).verdict==Verdict::Unknown);
}
