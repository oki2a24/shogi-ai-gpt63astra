#include "eval.hpp"
#include <cassert>
#include <iostream>
using namespace nagi;
int main(){
    // why: 利きから絞った詰み候補に非合法手や逃れのある手を混ぜない。
    Board b;
    int hits=0;
    for(std::string word;std::cin>>word;){
        if(word=="startpos") b=parse(initial);
        else{
            auto m=legal(b,word);
            assert(m);
            play(b,m);
        }
        if(checkers(b)){std::cout<<"-\n";continue;}
        Move m=0;
        evaluate(b,&m);
        if(!m){std::cout<<"-\n";continue;}
        assert(legal(b,usi(m))==m);
        Board c=b;
        play(c,m);
        Moves list;
        generate(c,list);
        assert(checkers(c)&&list.n==0);
        std::cout<<usi(m)<<std::endl;
        ++hits;
    }
    assert(hits>0);
}
