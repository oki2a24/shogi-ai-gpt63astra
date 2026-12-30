#include "value.h"
#include <cassert>
using namespace tk;
int main(){
    init();initEval();
    // why: 同じ局面で学習時と対局時の加点が異なれば、学習時の損失が意味を失う。
    mt19937 gen(957);
    for(auto& a:weight)a=int(gen()%41)-20;
    initEval();
    Board b=read(initial);
    for(int i=0;i<3600;i++){
        vector<int> terms;
        int v=evaluate<true>(b,&terms);
        for(int a:terms)v+=(a>0?1:-1)*weight[abs(a)-1];
        assert(evaluate(b)==v);
        Moves moves;generate(b,moves);
        b=moves.n&&i%150?play(b,moves.m[gen()%moves.n]):read(initial);
    }
    cout<<"評価値と特徴量 3600局面一致"<<endl;
}
