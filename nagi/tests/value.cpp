#include "eval.hpp"
#include <cassert>
#include <iostream>
using namespace nagi;
int main(){
    // why: 手番に合わせた反転で同価となり、攻撃用の持駒と守りの金を評価できること。
    auto score=[](std::string text){return evaluate(parse(text));};
    int g=score("7lk/7p1/7S1/9/9/9/9/9/K8 b G 1");
    assert(g>score("7lk/7p1/7S1/9/9/9/9/9/K8 b P 1"));
    assert(g==score("8k/9/9/9/9/9/1s7/1P7/KL7 w g 1"));
    assert(score("4k4/9/9/9/9/9/9/4G4/4K4 b - 1")>
           score("4k4/9/9/9/9/9/9/G8/4K4 b - 1"));
    // why: 表引きにした実戦用の評価と、学習時の個別の特徴の加算を等しくする。
    Board b=parse(initial);
    for(int n=1;n<=2000;n++){
        int value=evaluate(b);
        Features f;
        int slow=extract(b,f);
        for(int j=0;j<f.n;j++){
            int id=f.ids[j];
            assert(id&&abs(id)<dimensions);
            slow+=(id>0?1:-1)*weights[abs(id)];
        }
        assert(value==std::clamp(slow,-25000,25000));
        Moves m;
        generate(b,m);
        if(!m.n||n%180==0) b=parse(initial);
        else play(b,m.m[(137*n+41)%m.n]);
    }
    std::cout<<"玉の守備・手番と学習評価2000局面一致\n";
}
