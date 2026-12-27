#include "evaluate.h"
#include <cassert>
#include <iostream>
using namespace hayate;
namespace {
int score(std::string_view text){
    Position p;
    assert(parse(p,text));
    return evaluate(p);
}
void rotation(){
    // why: 先後反転しても優劣は変わらず、左右の端でも同じ評価になるべき。
    int a=score("2k6/1g4+b2/1pp6/9/7R1/9/4P4/6GK1/5S3 b NLp 1");
    int b=score("3s5/1kg6/4p4/9/1r7/9/6PP1/2+B4G1/6K2 w Pnl 1");
    int c=score("6k2/2+b4g1/6pp1/9/1R7/9/4P4/1KG6/3S5 b NLp 1");
    assert(a==b && a==c);
    assert(std::abs(score(Start))<50);
}
void profit(){
    // why: 盤上の生駒・成駒、持ち駒の価値と歩100点の尺度を検査する。
    int empty=score("4k4/9/9/9/9/9/9/9/4K4 b - 1");
    int pawn=score("4k4/9/9/9/4P4/9/9/9/4K4 b - 1");
    int promoted=score("4k4/9/9/9/4+P4/9/9/9/4K4 b - 1");
    assert(pawn>empty+60 && pawn<empty+180 && promoted>pawn+260);
    assert(score("4k4/9/9/9/9/9/9/9/4K4 b R 1")>empty+900);
    assert(score("4k4/9/9/9/9/9/9/9/4K4 b g 1")<empty-430);
    assert(std::abs(score("4k4/9/9/9/9/9/9/9/4K4 b 2R2B4G4S4N4L18P 1"))<29000);
}
void shape(){
    // why: 駒の枚数が同じでも、玉を囲う金銀や大駒の進入路に価値がある。
    assert(score("3k5/9/9/9/9/9/6PPP/6SK1/5G3 b - 1")>
           score("3k5/9/9/9/9/9/6PPP/2S4K1/1G7 b - 1"));
    assert(score("2k6/9/9/9/9/9/8P/7R1/5K3 b - 1")>
           score("2k6/9/9/9/9/9/7P1/7R1/5K3 b - 1"));
    assert(score("3k5/9/9/9/9/9/6PPP/6SK1/5G3 b r 1")>
           score("3k5/9/9/9/9/9/1P4P1P/6SK1/5G3 b r 1"));
}
}
int main(){
    // why: 各観点の比較を同じ手番基準で行い、符号の取り違えを検出する。
    rotation();
    profit();
    shape();
    std::cout<<"評価の対称性と駒の働き OK\n";
}
