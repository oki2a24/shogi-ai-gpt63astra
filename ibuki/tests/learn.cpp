#include "learn.hpp"
#include <cassert>
#include <random>
#include <iostream>
using namespace ibuki;
int main(){
    // why: 先後と盤の向きを切り替えた際に、学習式と対局時の表引きが同じ点数になるか確かめる。
    std::mt19937 rng(671);
    Board b=parse(start);
    int verified=0;
    for(int i=0;i<1800;i++){
        auto sample=features(b);
        int score=sample.base;
        for(int f:sample.terms){
            assert(f&&std::abs(f)<Features);
            score+=(f>0?1:-1)*weight(std::abs(f));
        }
        assert(evaluate(b)==std::clamp(score,-24000,24000));
        // why: 静止探索で返す駒打ちの詰みも王手かつ合法応手ゼロでなければならない。
        Move finish=0;
        if(!checkers(b)) evaluate(b,&finish);
        if(finish){
            assert(drop(finish)&&find(b,usi(finish))==finish);
            auto next=play(b,finish);
            Moves replies;generate(next,replies);
            assert(checkers(next)&&!replies.n);
            ++verified;
        }
        Moves list;generate(b,list);
        if(!list.n||i%160==159) b=parse(start);
        else b=play(b,list.v[rng()%list.n]);
    }
    std::cout<<"駒打ちの詰み "<<verified<<"件確認\n";
    std::cout<<"学習式と高速評価 1800局面一致\n";
}
