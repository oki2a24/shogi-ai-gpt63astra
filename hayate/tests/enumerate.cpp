#include "position.h"
#include <iostream>
using namespace hayate;
int main(){
    // why: 独立した検査プログラムに全候補を渡し、指さなかった合法手の欠落も検出する。
    Position p;
    for(std::string word;std::cin>>word;){
        if(word=="startpos"){
            if(!parse(p,Start))return 1;
        }else{
            auto m=findMove(p,word);
            if(!m)return 1;
            play(p,m);
        }
        std::cout<<inCheck(p)<<" "<<declareWin(p);
        for(auto mode:{Checks,Tactics,All}){
            Moves moves;
            generate(p,moves,mode);
            std::cout<<"|";
            for(auto m:moves)std::cout<<' '<<name(m);
        }
        std::cout<<std::endl;
    }
}
