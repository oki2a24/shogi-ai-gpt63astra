#include "engine.hpp"
#include <random>
using namespace sa;
int main(){
    initBoard();
    std::mt19937 g(31969);
    int total=0,tests=0;
    for(int i=0;i<52;i++){
        Board b=load(flat);
        for(int j=0;j<165;j++){
            Batch legalMoves;generate(b,legalMoves);
            if(!legalMoves.n)break;
            Bits pins=~Bits(0);
            // why: 事前に枝刈りした王手候補があれば、移動後に開く射線を見失う。
            for(int n=0;n<legalMoves.n;n++){
                Move m=legalMoves.m[n];
                total++;
                auto child=moved(b,m);
                if(check(child)){
                    assert(mayCheck(b,m,arrival(b,m),pins));tests++;
                }
            }
            b=moved(b,legalMoves.m[g()%legalMoves.n]);
        }
    }
    std::cout<<total<<"候補、"<<tests<<"王手の漏れなし\n";
}
