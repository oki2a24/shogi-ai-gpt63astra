#include "board.hpp"
#include <cassert>
using namespace mio;

// why: 不成や回避の漏れを初形からの既知の総数で検出する。
long long count(const Pos& p,int d){
    Moves l; generate(p,l);
    if(d==1)return l.n;
    long long total=0;
    for(int i=0;i<l.n;i++)total+=count(next(p,l.a[i]),d-1);
    return total;
}
int main(int argc,char**){
    init();
    Pos p=parse(initial);
    const int expected[]={0,30,900,25470,719731,19861490,547581517};
    for(int i=1;i<=(argc>1?6:4);i++){
        auto n=count(p,i); std::cout<<i<<"手 "<<n<<std::endl;
        assert(n==expected[i]);
    }
    // why: 王手をかける歩が取れる場合と打ち歩詰めを区別する。
    assert(!readMove(parse("3lkl3/9/4G4/9/9/9/9/9/K8 b P 1"),"P*5b"));
    assert(readMove(parse("3lkl3/9/9/9/9/9/9/9/K8 b P 1"),"P*5b"));
    // why: 行き所と二歩を駒打ち・盤上移動の両方で検査する。
    p=parse("k8/4P4/9/2S6/9/9/9/9/K8 b PN 1");
    for(auto s:{"P*5d","P*4a","N*6b","5b5a"})assert(!readMove(p,s));
    for(auto s:{"5b5a+","7d6c","7d6c+","N*6c"})assert(readMove(p,s));
    // why: 飛車の射線の遮蔽を外すと自玉が王手を受ける。
    assert(!readMove(parse("k3r4/9/9/9/9/9/9/4G4/4K4 b - 1"),"5h6h"));
    // why: 敵陣10枚でも先手27点では宣言できない。
    assert(!declaration(parse("GSGSKGSGS/PP7/9/9/9/9/9/9/4k4 b 2RB2P 1")));
    assert(declaration(parse("GSGSKGSGS/PP7/9/9/9/9/9/9/4k4 b 2RB3P 1")));
}
