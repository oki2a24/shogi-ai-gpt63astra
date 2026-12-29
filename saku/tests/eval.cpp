#include "value.hpp"
#include <random>
using namespace sa;
int main(){
    initBoard();initValue();
    auto one=load("7k1/9/9/9/9/9/9/9/3K5 b RG 1");
    auto other=load("5k3/9/9/9/9/9/9/9/1K7 w rg 1");
    // why: 先後を入れ替えた同じ配置を手番によらず同じ基準で扱う。
    assert(evaluate(one)==evaluate(other)&&evaluate(one)>800);
    std::mt19937 gen(948);
    int checked=0;
    for(int game=0;game<25;game++){
        auto b=load(flat);
        for(int i=0;i<150;i++){
            // why: 実戦用の表の圧縮によって訓練用の特徴との食い違いが生じないかを調べる。
            Row r;
            int normal=evaluate(b);
            evaluate(b,&r);
            int v=r.offset;
            for(int x:r.index){
                assert(x&&abs(x)<width);
                v+=x<0?-params[-x]:params[x];
            }
            assert(v==normal);
            checked++;
            Batch moves;generate(b,moves);
            if(!moves.n)break;
            b=moved(b,moves.m[gen()%moves.n]);
        }
    }
    std::cout<<checked<<"局面の評価一致\n";
}
