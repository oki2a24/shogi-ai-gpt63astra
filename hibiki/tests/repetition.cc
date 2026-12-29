#include "read.h"
#include <cassert>
using namespace hibiki;
int main(){
    setup();
    auto repeat=[](std::string position,std::array<std::string,4> moves,int expected){
        State s=decode(position);
        Trail history{{s.hash,bool(checkers(s))}};
        for(int i=0;i<12;i++){
            assert(outcome(history,0)==ongoing);
            Action m=legalMove(s,moves[i%4]);
            assert(m);
            s=play(s,m);
            history.push_back({s.hash,bool(checkers(s))});
        }
        assert(outcome(history,0)==expected);
        assert(outcome(history,1)==ongoing);
    };
    // why: 作った数値の鍵だけでなく、実際に玉の往復が四度目に引き分けになるか調べる。
    repeat("4k4/9/9/9/9/9/9/9/4K4 b - 1",{"5i4i","5a4a","4i5i","4a5a"},0);
    // why: 連続王手で局面を繰り返した側を、開始手番をずらしても必ず負けにする。
    repeat("4k4/9/5R3/9/9/9/9/9/K8 b - 1",{"4c5c","5a4a","5c4c","4a5a"},-1);
    repeat("4k4/9/4R4/9/9/9/9/9/K8 w - 2",{"5a4a","5c4c","4a5a","4c5c"},1);
    // why: 後手だけが宣言可能な27点で王手がかかれば宣言できない。
    assert(win(decode("4K4/9/9/9/9/9/9/6pp1/rbsgkgsbr w p 1")));
    assert(!win(decode("4K4/9/9/9/9/9/9/6pp1/rbsgkgsbr w - 1")));
    assert(!win(decode("4K4/9/9/9/9/9/9/4G1pp1/rbsgkgsbr w p 1")));
    std::cout<<"千日手・連続王手・後手27点の境界 OK\n";
}
