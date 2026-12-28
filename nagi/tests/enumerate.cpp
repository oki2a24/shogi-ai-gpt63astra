#include "board.hpp"
#include <iostream>
using namespace nagi;
int main(){
    // why: 実際に選ばなかった王手や回避手も独立審判と比較する。
    Board b;
    for(std::string word;std::cin>>word;){
        if(word=="startpos") b=parse(initial);
        else{
            auto m=legal(b,word);
            if(!m) return 1;
            play(b,m);
        }
        Moves a,q;
        generate(b,a);
        generate(b,q,checkers(b),true);
        std::cout<<bool(checkers(b))<<' '<<declareWin(b)<<'|';
        for(int i=0;i<a.n;i++){
            Board c=b;
            play(c,a.m[i]);
            if(checkers(c)) std::cout<<usi(a.m[i])<<' ';
        }
        for(auto moves:{&q,&a}){
            std::cout<<'|';
            for(int i=0;i<moves->n;i++) std::cout<<usi(moves->m[i])<<' ';
        }
        std::cout<<std::endl;
    }
}
