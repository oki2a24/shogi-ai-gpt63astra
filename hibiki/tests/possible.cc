#include "read.h"
#include <cassert>
#include <random>
using namespace hibiki;
int main(){
    setup();
    std::mt19937 random(89325);
    int checks=0,moves=0;
    for(int trial=0;trial<50;trial++){
        State s=decode(start);
        for(int i=0;i<160;i++){
            List all;list(s,all);
            if(!all.size)break;
            Map hide=~Map(0);
            // why: 開き王手や不成による王手を、子局面を作る前に捨ててはならない。
            for(int j=0;j<all.size;j++){
                auto a=all.items[j];moves++;
                if(checkers(play(s,a))){
                    assert(possibleCheck(s,a,pieceAfter(s,a),goal(a),hide));
                    checks++;
                }
            }
            s=play(s,all.items[random()%all.size]);
        }
    }
    std::cout<<moves<<"候補のうち王手"<<checks<<"件がすべて検査対象\n";
}
