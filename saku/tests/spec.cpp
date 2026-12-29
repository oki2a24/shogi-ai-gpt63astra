#include "board.hpp"
#include <cassert>
using namespace sa;
long long tree(const Board& b,int n){
    Batch a;generate(b,a);
    long long z=0;
    if(n==1)return a.n;
    for(int i=0;i<a.n;i++)z+=tree(moved(b,a.m[i]),n-1);
    return z;
}
int main(int argc,char**){
    initBoard();
    // why: 王手を回避しない手とピンされた駒が横に動く手を両方排除する。
    auto b=load("8k/9/9/9/9/4r4/9/4G4/4K4 b SPN 1");
    assert(!lookup(b,"5h4h")&&lookup(b,"5h5g"));
    assert(!lookup(b,"N*4b")&&!lookup(b,"P*4a"));
    b=load("8k/9/9/9/9/4r4/9/9/4K4 b SPN 1");
    assert(!lookup(b,"S*4h")&&lookup(b,"P*5h"));
    // why: 歩の打ち場所によって二歩と打ち歩詰めを判定し、成りの選択権を守る。
    b=load("7lk/4P2p1/2S4S1/9/9/9/9/9/K8 b P 1");
    assert(!lookup(b,"P*1b")&&!lookup(b,"P*5c")&&lookup(b,"P*3b"));
    assert(!lookup(b,"5b5a")&&lookup(b,"5b5a+"));
    assert(lookup(b,"7c6d")&&lookup(b,"7c6d+"));
    assert(lookup(load("7lk/7p1/9/9/9/9/9/9/K8 b P 1"),"P*1b"));
    // why: 27点での宣言は後手だけに認められる。
    assert(!declare(load("GRBSKSBRG/P7P/9/9/9/9/9/9/4k4 b P 1")));
    assert(declare(load("GRBSKSBRG/P7P/9/9/9/9/9/9/4k4 b 2P 1")));
    assert(declare(load("4K4/9/9/9/9/9/9/p7p/grbsksbrg w p 1")));
    // why: 平手の全着手列で成りや空き筋の更新漏れを検出する。
    int known[]={1,30,900,25470,719731,19861490,547581517};
    for(int d=1;d<=(argc>1?6:4);d++){
        auto total=tree(load(flat),d);
        std::cout<<d<<" "<<total<<std::endl;
        assert(total==known[d]);
    }
}
