#include "game.h"
#include <cassert>
using namespace hibiki;
long long visit(const State& s,int d){
    List legal;
    list(s,legal);
    if(d==1)return legal.size;
    long long n=0;
    for(int j=0;j<legal.size;j++)n+=visit(play(s,legal.items[j]),d-1);
    return n;
}
int main(int argc,char**){
    setup();
    // why: 一見合法な一手を返せても全応手の漏れが深い段で表れる。
    int answers[]={0,30,900,25470,719731,19861490,547581517};
    for(int d=1;d<=(argc==1?4:6);d++){
        auto n=visit(decode(start),d);
        std::cout<<d<<" "<<n<<std::endl;
        assert(n==answers[d]);
    }
    // why: 玉が取れる歩打ちと取り返される打ち歩詰めを区別する。
    assert(!legalMove(decode("7lk/7p1/7S1/9/9/9/9/9/4K4 b P 1"),"P*1b"));
    assert(legalMove(decode("7lk/7p1/9/9/9/9/9/9/4K4 b P 1"),"P*1b"));
    // why: ピンされた駒を動かす手、二歩、行き所と任意成りを照合する。
    State s=decode("k4r3/2P6/9/3S5/9/9/9/5G3/5K3 b PLN 1");
    for(auto m:{"4h3h","7b7a","P*7d","L*5a","N*5b"})assert(!legalMove(s,m));
    for(auto m:{"7b7a+","6d5c","6d5c+","P*8e","4h4g"})assert(legalMove(s,m));
    // why: 先手の敵陣駒数と点数の境界を検査する。
    assert(win(decode("RBGSKGSBR/1PP6/9/9/9/9/9/9/4k4 b 2P 1")));
    assert(!win(decode("RBGSKGSBR/1PP6/9/9/9/9/9/9/4k4 b P 1")));
}
