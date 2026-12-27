#include "rules.hpp"
#include <cassert>
#include <iostream>
using namespace dawn;

uint64_t count(const Board &p, int n) {
    List l;
    generate(p,l);
    if (n==1) return l.size;
    uint64_t total=0;
    for (auto m:l) total+=count(play(p,m),n-1);
    return total;
}

void counts(bool deep) {
    // why: 合法手の漏れや重複、連続更新に伴う破損を既知の総数で検出する。
    long long known[]={0,30,900,25470,719731,19861490,547581517};
    for (int d=1; d<=(deep?6:4); ++d) {
        long long n=count(read(Start),d);
        std::cout<<"perft "<<d<<" "<<n<<std::endl;
        assert(n==known[d]);
    }
}

void special() {
    // why: 歩打ちの禁止条件と金打ちの合法な詰みを区別する。
    auto p=read("7lk/7p1/7S1/9/9/9/9/9/K8 b GP 1");
    assert(!findMove(p,"P*1b") && findMove(p,"G*1b"));
    p=read("8k/9/9/9/4P4/9/9/9/K8 b P 1");
    assert(!findMove(p,"P*5f") && findMove(p,"P*4f") && !findMove(p,"P*4a"));
    // why: 成りを選べる場合と不成では動けなくなる場合を分ける。
    p=read("8k/4P4/9/3S5/9/9/9/9/K8 b - 1");
    assert(findMove(p,"6d6c+") && findMove(p,"6d6c"));
    assert(!findMove(p,"5b5a") && findMove(p,"5b5a+"));
    // why: 王手放置、玉の背後とピンによる開き王手を許さない。
    p=read("4r3k/9/9/9/9/9/4G4/4K4/9 b - 1");
    assert(!findMove(p,"5g4g") && findMove(p,"5g5f"));
    p=read("4r3k/9/9/9/9/9/9/4K4/9 b S 1");
    assert(!findMove(p,"5h5i") && !findMove(p,"S*4e") && findMove(p,"S*5g"));
    // why: SFENの枚数超過から持駒配列の範囲外を参照させない。
    for (auto s:{"9/9/9/9/9/9/9/9/9 b 19P 1","9/9/9/9/9/9/9/9/9 x - 1",
                 "9/9/9/9/9/9/9/9/9 b 999999999999999S 1"}) {
        try {read(s); assert(false);} catch (const std::invalid_argument &) {}
    }
}

void entering() {
    // why: 入玉時は敵陣の10枚と持駒の点を合わせ、先後で閾値を変える。
    assert(!declaration(read("KPPPPPPPP/PP7/9/9/9/9/9/9/8k b 2RB2G 1")));
    assert(declaration(read("KPPPPPPPP/PP7/9/9/9/9/9/9/8k b 2RB3G 1")));
    assert(declaration(read("K8/9/9/9/9/9/9/7pp/ppppppppk w 2rb2g 1")));
    assert(!declaration(read("KPPPPPPPP/P8/9/9/9/9/9/9/8k b 2R2B 1")));
}

void roundtrip() {
    // why: 成駒を取ると生駒で持駒となり、打った後はSFENから直接読んだ局面と一致する。
    Board b=read("8k/9/9/4+b4/4G4/9/9/9/K8 b - 1");
    for (auto word:{"5e5d","1a1b","B*4e"}) {
        auto m=findMove(b,word);
        assert(m);
        b=play(b,m);
    }
    assert(b.key==read("9/8k/9/4G4/5B3/9/9/9/K8 w - 4").key);
    // why: 入玉条件を満たしても王手されていたら宣言できない。
    assert(!declaration(read("KPPPPPPPP/1PP6/r8/9/9/9/9/9/8k b R2B3G 1")));
}

int main(int argc,char**) {
    counts(argc>1);
    // why: 持駒の増減を挟んでも同一盤面とSFENの識別値を一致させる。
    auto p=read("8k/9/9/4p4/4P4/9/9/9/K8 b - 1");
    assert(play(p,findMove(p,"5e5d")).key==read("8k/9/9/4P4/9/9/9/9/K8 w P 2").key);
    special();
    entering();
    roundtrip();
}
