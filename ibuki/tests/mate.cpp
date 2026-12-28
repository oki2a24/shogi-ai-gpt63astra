#include "mate.hpp"
#include <cassert>
#include <iostream>
using namespace ibuki;
int main(){
    // why: 王手が存在しない不詰と、証明が間に合わない未解決を区別する。
    assert(solve(parse(start),{},1000).state==No);
    auto p=parse("7l1/6ppk/9/9/9/9/9/7R1/K8 b GS 1");
    assert(solve(p,[]{return true;},20000).state==Unknown);
    assert(solve(p,{},1).state==Unknown);
    // why: 先後を反転しても、合駒を含めて詰みが成立する必要がある。
    for(auto [s,len]:std::initializer_list<std::pair<const char*,int>>{
        {"7lk/7p1/7S1/9/9/9/9/9/K8 b GP 1",1},
        {"3lkl3/3p1p3/4b4/3NR4/9/9/9/9/K8 b l 1",3},
        {"7l1/6ppk/9/9/9/9/9/7R1/K8 b GS 1",7},
        {"8k/1r7/9/9/9/9/9/KPP6/1L7 w gs 1",7}}){
        auto b=parse(s);
        auto r=solve(b,{},700000);
        std::cout<<len<<"手詰 "<<r.line.size()<<"手 "<<r.nodes<<"節点"<<std::endl;
        assert(r.state==Yes&&int(r.line.size())==len);
        for(auto m:r.line){assert(find(b,usi(m)));b=play(b,m);}
        Moves replies;generate(b,replies);
        assert(!replies.n&&checkers(b));
    }
}
