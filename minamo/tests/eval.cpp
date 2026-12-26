#include "core.h"
#include <cstdio>
#include <cstdlib>

using namespace minamo;

namespace {
int errors=0;

void expect(bool ok,const char* message) {
    if (!ok) {
        std::fprintf(stderr,"%s\n",message);
        ++errors;
    }
}

int score(std::string_view sfen) {
    State s;
    if (!load(sfen,s)) {
        std::fprintf(stderr,"テスト局面が不正です。%s\n",std::string(sfen).c_str());
        std::exit(1);
    }
    return evaluate(s);
}

void material() {
    // why: 盤上の駒や持ち駒を無視したり、詰みと同等の点数を付けたりすると探索の比較が破綻する。
    int equal=score("4k4/9/9/9/9/9/9/9/4K4 b - 1");
    expect(std::abs(equal)<50,"対称な局面は互角");
    int reserve=score("4k4/9/9/9/9/9/9/9/4K4 b P 1");
    expect(reserve>equal+65 && reserve<equal+170,"持ち歩の価値が歩一枚相当");
    expect(score("4k4/9/9/9/9/9/9/9/4K4 b R 1")>equal+950,"持ち飛車の価値");
    expect(score("4k4/9/9/9/9/9/9/9/4K4 w R 1")<-850,"手番が変わると駒損");
    int pawn=score("4k4/9/9/9/3P5/9/9/9/4K4 b - 1");
    int tokin=score("4k4/9/9/9/3+P5/9/9/9/4K4 b - 1");
    expect(pawn>equal+65 && tokin>pawn+250,"盤上の歩と成りの価値");
    int deficit=score("4k4/9/9/9/9/9/9/9/4K4 w 2R2B4G4S4N4L18P 1");
    expect(deficit<-10000 && deficit>-MateBound,"全駒を渡しても詰みとは区別");
}

void kingSafety() {
    // why: 同じ枚数でも守りが離れた玉と金銀に囲われた玉は寄せやすさが違う。
    int castle=score("9/1k7/9/9/9/9/9/6SK1/5G3 b - 1");
    int loose=score("9/1k7/9/9/9/9/9/1S5K1/2G6 b - 1");
    expect(castle>loose,"金銀の囲い");
    int close=score("4k4/9/5+R3/9/9/9/9/9/4K4 b - 1");
    int far=score("4k4/9/+R8/9/9/9/9/9/4K4 b - 1");
    expect(close>far,"敵玉に迫る竜");
    int withGold=score("4k4/9/5+R3/9/9/9/9/9/4K4 b G 1");
    int farWithGold=score("4k4/9/+R8/9/9/9/9/9/4K4 b G 1");
    expect(withGold-farWithGold>close-far,"持ち金を打ち込める竜の利き");
}

void pawnShelter() {
    // why: 玉頭の歩を失うと、相手の持ち飛車を打たれたときに直接王手がかかる。
    int shield=score("4k4/9/9/9/9/9/6PPP/6SK1/5G1NL b r 1");
    int gap=score("4k4/9/9/9/9/9/2P3P1P/6SK1/5G1NL b r 1");
    expect(shield>gap,"玉頭の歩の守り");
}

void dropRisks() {
    // why: 同じ持ち桂でも、王手される両地点を先手の歩が守っていれば危険が減る。
    int protectedKing=score("4k4/9/9/9/9/9/9/3P1P3/4K4 b - 1");
    int openKing=score("4k4/9/9/9/9/9/9/1P5P1/4K4 b - 1");
    int protectedKnight=score("4k4/9/9/9/9/9/9/3P1P3/4K4 b n 1");
    int openKnight=score("4k4/9/9/9/9/9/9/1P5P1/4K4 b n 1");
    expect(openKing-openKnight>protectedKing-protectedKnight,"受けにくい桂打ちの王手");
}

void initiative() {
    // why: 浮いた銀への当たりは、攻め方がすぐ取れる手番で重く見る。
    int take=score("4k4/9/9/3p5/3S5/9/9/9/4K4 w - 1");
    int move=score("4k4/9/9/3p5/3S5/9/9/9/4K4 b - 1");
    int noTake=score("4k4/9/9/5p3/3S5/9/9/9/4K4 w - 1");
    int noMove=score("4k4/9/9/5p3/3S5/9/9/9/4K4 b - 1");
    expect(take+move>noTake+noMove,"すぐに取れる浮き駒");
}

void activity() {
    // why: 大駒の利きを遮る味方の歩や、支えのない駒への当たりを無視すると駒の働きを誤る。
    int blocked=score("6k2/9/9/9/9/9/7P1/7R1/2K6 b - 1");
    int open=score("6k2/9/9/9/9/9/8P/7R1/2K6 b - 1");
    expect(open>blocked,"開いた飛車先");
    int danger=score("4k4/9/9/3p5/3S5/9/9/9/4K4 b - 1");
    int safe=score("4k4/9/9/5p3/3S5/9/9/9/4K4 b - 1");
    expect(safe>danger,"銀が歩に取られる危険");
}

void oneKing() {
    // why: 詰将棋の攻方の玉が省略されても、残った玉への攻めと持駒を評価する。
    int value=score("4k4/9/9/9/9/9/9/9/9 b G 1");
    expect(value>0 && value<MateBound,"片玉の評価");
}

void symmetry() {
    // why: 先後を交換し盤を180度回しても手番から見た有利不利は変わらない。
    int a=score("6k2/9/4+b4/7p1/9/9/9/2G4R1/2K6 b S 1");
    int b=score("6k2/1r4g2/9/9/9/1P7/4+B4/9/2K6 w s 1");
    expect(a>0 && a==b,"先後反転の対称性");
}
}

int main() {
    // why: 評価値の単位・手番と、駒の働きに基づく局面間の順序を検査する。
    material();
    kingSafety();
    pawnShelter();
    activity();
    dropRisks();
    initiative();
    symmetry();
    oneKing();
    return errors ? 1 : 0;
}
