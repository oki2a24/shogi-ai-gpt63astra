#include "evaluate.h"
#include "features.h"
#include "weights.h"
#include <random>
#include <cassert>
#include <iostream>
using namespace hayate;
namespace {
void compare(const Position& p){
    // why: 学習ツールの特徴の列挙と、実戦用の高速な評価で添字と符号を照合する。
    using namespace learn;
    int v[2]{},hit[2]{},tempo=0;
    features(p,[&](int j,int sign){
        assert(j>0&&j<Dim);
        int side=sign<0;
        if(j>=Stock+16)tempo+=weights[j];
        else if(j>=Attack&&j<Stock)hit[side]+=weights[j];
        else v[side]+=weights[j];
    });
    int delta[2];
    for(int c=0;c<2;c++)delta[c]=v[c]+hit[c];
    int expected=evaluateBase(p)+delta[p.turn]-delta[1-p.turn]+tempo;
    if(std::abs(expected)<28000)assert(expected==evaluate(p));
}
}
int main(){
    // why: 実際に局面を進めながら王手、成り、持ち駒の影響を含めて検査する。
    std::mt19937 random(509);
    for(int i=0;i<20;i++){
        Position p;
        assert(parse(p,Start));
        for(int j=0;j<150;j++){
            compare(p);
            Moves all;
            generate(p,all);
            if(!all.n)break;
            play(p,all.data[random()%all.n]);
        }
    }
    std::cout<<"学習時と対局時の評価の一致 OK\n";
}
