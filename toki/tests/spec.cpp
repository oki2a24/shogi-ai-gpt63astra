#include "shogi.h"
#include <cassert>
using namespace tk;

uint64_t countTree(const Board& p,int depth){
    if(!depth)return 1;
    Moves a;
    generate(p,a);
    if(depth==1)return a.n;
    uint64_t total=0;
    for(int i=0;i<a.n;i++)total+=countTree(play(p,a.m[i]),depth-1);
    return total;
}
int main(int argc,char**){
    init();
    // why: 王の逃げ場所を塞ぐと同じ歩打ちが打ち歩詰めへ変わる。
    assert(parse(read("8k/6G2/9/9/9/9/9/9/4K4 b P 1"),"P*1b"));
    assert(!parse(read("7lk/9/7G1/9/9/9/9/9/4K4 b P 1"),"P*1b"));
    // why: 歩が既にある筋でも、と金の筋であれば歩を打てる。
    Board b=read("4k4/9/6P2/9/2+P6/9/9/9/4K4 b P 1");
    assert(!parse(b,"P*3d")&&parse(b,"P*7d"));
    assert(parse(b,"3c3b+")&&parse(b,"3c3b"));
    assert(!parse(read("8k/1P7/9/9/9/9/9/9/4K4 b - 1"),"8b8a"));
    // why: 自玉が飛の王手を受けたら、合駒は射線上に限る。
    b=read("k3r4/9/9/9/9/9/9/9/4K4 b S 1");
    assert(parse(b,"S*5e")&&!parse(b,"S*6e"));
    // why: 入玉は玉を除いて10枚以上必要で、先後で閾値が異なる。
    assert(!win(read("RBGSKSGBR/P7P/9/9/9/9/9/9/8k b P 1")));
    assert(win(read("RBGSKSGBR/P7P/9/9/9/9/9/9/8k b 2P 1")));
    assert(win(read("8K/9/9/9/9/9/9/p7p/rbgsksgbr w p 1")));
    // why: 平手の全合法手列を数え、駒打ちや王手の漏れをまとめて検出する。
    uint64_t expected[]={1,30,900,25470,719731,19861490,547581517};
    for(int i=1;i<=(argc>1?6:4);i++){
        auto v=countTree(read(initial),i);
        std::cout<<i<<" "<<v<<std::endl;
        assert(v==expected[i]);
    }
}
