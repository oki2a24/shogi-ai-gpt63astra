#include "board.hpp"
#include <iostream>
using namespace ibuki;
int main(){
    // why: 独立審判と候補集合を丸ごと照合し、指されなかった合法手も検査する。
    Board b{};
    std::string s;
    while(std::cin>>s){
        if(s=="startpos") b=parse(start);
        else {
            Move m=find(b,s);
            if(!m) return 1;
            b=play(b,m);
        }
        Moves all,forcing;
        generate(b,all);
        generate(b,forcing,true);
        std::cout<<bool(checkers(b))<<' '<<declare(b)<<"|";
        for(auto m:all) if(checkers(play(b,m))) std::cout<<usi(m)<<' ';
        std::cout<<"|";
        for(auto m:forcing) std::cout<<usi(m)<<' ';
        std::cout<<"|";
        for(auto m:all) std::cout<<usi(m)<<' ';
        std::cout<<std::endl;
    }
}
