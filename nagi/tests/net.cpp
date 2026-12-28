#include "search.hpp"
#include <cassert>
#include <iostream>
using namespace nagi;
int main(){
    // why: 静止探索に入った直後でも、歩を突いた相手が金打ちや金寄りで詰む危険を読む。
    Search ai;
    Limit l;
    l.depth=1;
    for(auto text:{"7lk/7p1/p6S1/9/9/9/9/9/K8 w G 1",
                   "7lk/7p1/p8/9/9/9/9/9/K8 w R 1",
                   "7lk/7p1/p6SG/9/9/9/9/9/K8 w - 1"}){
        auto b=parse(text);
        auto r=ai.run(b,{},l,{legal(b,"9c9d")});
        std::cout<<r.score<<std::endl;
        assert(r.score==2-mateValue&&r.pv.size()==2);
        for(auto m:r.pv){
            assert(m==legal(b,usi(m)));play(b,m);
        }
        Moves moves;
        generate(b,moves);
        assert(!moves.n&&checkers(b));
        ai.reset();
    }
}
