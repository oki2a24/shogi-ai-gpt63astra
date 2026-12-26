#include "core.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <unordered_set>

using namespace minamo;

namespace {
int errors=0;

void expect(bool ok,const char* message) {
    if (!ok) {
        ++errors;
        std::cerr<<message<<'\n';
    }
}

State after(const char* moves) {
    State s;
    if (!load(Initial,s)) std::exit(1);
    std::istringstream input(moves);
    std::string token;
    while (input>>token) {
        List list;
        legal(s,list);
        auto it=std::find_if(list.begin(),list.end(),[&](Move m){return notation(m)==token;});
        if (it==list.end()) {
            std::cerr<<"テストの手順に非合法手 "<<token<<'\n';
            std::exit(1);
        }
        apply(s,*it);
    }
    return s;
}

void mainLine() {
    // why: 定跡内は先後どちらでも合法手を指し、同一局面を繰り返さずに探索へ戻る。
    State s=after("");
    std::unordered_set<uint64_t> seen;
    bool drop=false;
    while (Move m=opening(s)) {
        List list;
        legal(s,list);
        if (std::find(list.begin(),list.end(),m)==list.end() || !seen.insert(s.key).second) {
            expect(false,"本線に非合法手または循環あり");
            return;
        }
        drop|=isDrop(m);
        apply(s,m);
    }
    expect(seen.size()>=20,"初期局面から先後の駒組みを案内できる");
    expect(drop,"飛車先の歩交換と歩打ちに対応する");
}

void branches() {
    // why: 相手の初手・戦型が変わっても、登録した局面にはそれぞれ適切な応手がある。
    for (auto line : {"2g2f 8c8d 7g7f","2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 2e2d",
                      "7g7f 8c8d 6g6f 3c3d 7i6h","7g7f 8c8d 6g6f 3c3d 8h7g 8d8e 2h6h",
                      "2g2f 3c3d 2f2e 8c8d","7g7f 3c3d 8h2b+","7g7f","2g2f","5g5f","2g2f 3c3d","2g2f 3c3d 2f2e 2b3c 7g7f 4c4d",
                      "7g7f 8c8d 2g2f 8d8e 8h7g 3c3d 7i8h 4a3b 6i7h 2b7g+",
                      "7g7f 3c3d 2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 2e2d 2c2d 2h2d"}) {
        State s=after(line);
        List list;
        legal(s,list);
        Move m=opening(s);
        if (std::find(list.begin(),list.end(),m)==list.end()) {
            std::cerr<<"分岐で合法な応手なし "<<line<<'\n';
            ++errors;
        }
    }
}

void transposition() {
    // why: 登録した手順以外で同じ局面になっても、同じ定跡手を返す。
    auto a=after("2g2f 8c8d 2f2e 8d8e 6i7h 4a3b");
    auto b=after("6i7h 4a3b 2g2f 8c8d 2f2e 8d8e");
    expect(a.key==b.key && opening(a) && opening(a)==opening(b),"手順前後の一致");
}

void outside() {
    // why: 未登録の局面や手番の異なる局面に定跡を誤適用すると探索の機会を失う。
    expect(!opening(after("9i9h")),"未登録の初手");
    State reversed;
    if (!load("lnsgkgsnl/1r5b1/ppppppppp/9/9/9/PPPPPPPPP/1B5R1/LNSGKGSNL w - 1",reversed))
        std::exit(1);
    expect(!opening(reversed),"後手番の初期配置");
}
}

int main() {
    // why: 定跡の登録・参照・探索への引き継ぎをまとめて検査する。
    mainLine();
    branches();
    transposition();
    outside();
    return errors ? 1 : 0;
}
