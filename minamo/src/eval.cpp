#include "core.h"
#include <algorithm>

namespace minamo {
namespace {
int count(Bits b) {
    return std::popcount(uint64_t(b))+std::popcount(uint64_t(b>>64));
}

constexpr Bits camp[]={bit(27)-1, Board^(bit(54)-1)};

constexpr int distance(int a,int b) {
    return a>b ? a-b : b-a;
}

// 各駒の置き場所と玉までの距離を先に計算する。片玉なら距離は最大値とする。
constexpr auto tables=[] {
    /// 先手向きの駒の価値と、玉から各マスまでの最短歩数。
    struct Tables {
        int16_t value[15][81];
        uint8_t steps[82][81];
    } tab{};
    for (int pos=0;pos<81;++pos) {
        int rank=pos/9, wing=distance(pos%9,4);
        for (int k=0;k<81;++k)
            tab.steps[k][pos]=std::max(distance(k/9,rank),distance(k%9,pos%9));
        tab.steps[None][pos]=8;
        for (int t=Lance;t<=Dragon;++t) tab.value[t][pos]=price[t];

        // 金銀は初期位置から一段上がる。桂は歩の後ろから跳ねられる位置を好む。
        tab.value[Silver][pos]+=(rank==8 ? -25 : 4)-wing*2;
        tab.value[Gold][pos]+=(rank==8 ? -12 : 0)-wing*2;
        tab.value[Knight][pos]+=(rank==8 ? -18 : rank<4 ? -16 : 7)-wing*3;
        tab.value[Lance][pos]+=rank<4 ? 4 : -4;
        tab.value[Bishop][pos]-=15;
        tab.value[Rook][pos]-=26;
        tab.value[Horse][pos]-=24;
        tab.value[Dragon][pos]-=32;
        // 中央の戦いから離れた玉を優先。敵陣まで進めば入玉の価値を評価する。
        constexpr int kingRank[]={110,110,72,-12,-55,-52,-33,4,0};
        constexpr int kingFile[]={-42,-15,16,38,32};
        tab.value[King][pos]=kingRank[rank]+(rank>=6 ? kingFile[wing] : 0);
    }
    return tab;
}();

/// 一方の駒による利きと、盤上・持駒の評価。
struct Force {
    Bits guards=0, twice=0, ring=0, pawnAttacks=0, entry=0;
    int score=0, pressure=0;
};

// 盤上の駒を一度ずつ走査して両玉との関係と可動域を調べる。
Force survey(const State& s,int side) {
    Force f;
    int king=s.king[side], enemy=s.king[side^1];
    Bits ours=s.side[side], occupied=s.occupied();
    if (king!=None) {
        f.ring=attacks(piece(side,King),king,occupied);
        f.score=tables.value[King][orient(king,side)];
    }

    auto hand=s.stock[side];
    constexpr int reserve[]={0,108,324,374,505,865,1050,584};
    for (int t=Pawn;t<=Gold;++t) f.score+=hand[t]*reserve[t];
    // 最初の一歩は継ぎ歩、垂れ歩、合駒に使える。
    if (hand[Pawn]) f.score+=18;
    // 種類が異なると、王手と合駒の選択肢が増える。
    f.score+=18*((hand[Gold]>0)+(hand[Silver]>0)+(hand[Knight]>0)+(hand[Rook]>0));
    f.pressure=hand[Lance]+2*hand[Knight]+3*hand[Silver]+4*hand[Gold]
              +3*hand[Bishop]+5*hand[Rook];

    Bits pawns=ours&s.type[Pawn];
    f.guards=f.pawnAttacks=side ? (pawns<<9)&Board : pawns>>9;
    Bits front=side ? Board^(bit(45)-1) : bit(36)-1;
    f.score+=price[Pawn]*count(pawns)+14*count(pawns&front)+29*count(pawns&camp[side]);

    // 玉の一段・二段前の歩は縦からの攻めを遮る。飛車を打たれ得るときは特に重い。
    Bits shield=side ? (pawns>>9)|(pawns>>18) : ((pawns<<9)|(pawns<<18))&Board;
    if (shield&bit(king)) f.score+=s.stock[side^1][Rook] ? 28 : 15;

    Bits remaining=ours&~(pawns|s.type[King]);
    while (remaining) {
        int pos=pop(remaining), pc=s.sq[pos], t=kind(pc);
        Bits reach=attacks(pc,pos,occupied);
        f.twice|=f.guards&reach;
        f.guards|=reach;
        f.score+=tables.value[t][orient(pos,side)];
        int home=tables.steps[king][pos], away=tables.steps[enemy][pos];
        constexpr int guard[]={0,0,3,2,13,3,0,17,0,6,6,6,8,8,2};
        constexpr int attack[]={0,0,3,6,10,3,3,9,0,19,17,17,16,12,14};
        f.score+=std::max(0,4-home)*guard[t]+std::max(0,5-away)*attack[t];
        if (home<=2 && (t==Gold || t==Silver)) f.score+=26;

        constexpr int mobility[]={0,0,2,6,3,6,5,2,0,4,4,4,4,4,4};
        Bits targets=reach&~ours;
        f.score+=mobility[t]*count(targets);
        if (t==Rook || t==Bishop) f.entry|=targets&camp[side];
        if (t>King) f.pressure+=t>=Horse ? 4 : 2;
    }
    return f;
}

int relations(const State& s,int side,const Force& us,const Force& them) {
    Bits ours=s.side[side], occupied=s.occupied();
    Bits covered=us.guards|us.ring, hostile=them.guards|them.ring;
    Bits officers=ours&~(s.type[Pawn]|s.type[King]|s.type[Lance]);
    // 相手の利きが届かない成り込み先と、駒同士の支え合い。
    int value=(us.entry&~hostile) ? 53 : 0;
    value+=8*count(covered&officers)+3*count(covered&ours&s.type[Pawn]);
    value-=(s.turn==side ? 44 : 90)*count(officers&hostile&~covered);
    value-=42*count(officers&them.pawnAttacks);
    value+=4*count(us.guards&~occupied&~hostile);

    // 玉自身の利きは守備駒に含めない。玉の退路と、敵が駒を打てる接点を別に数える。
    if (!us.ring) return value;
    Bits safe=us.ring&~hostile;
    Bits breach=us.ring&them.guards&~us.guards;
    int defense=14*count(us.ring&us.guards)+6*count(us.ring&us.twice);
    defense+=16*count(us.ring&us.guards&ours&(s.type[Gold]|s.type[Silver]));
    int escape=count(safe&~ours);
    int danger=22*count(us.ring&them.guards)+21*count(breach)+13*count(us.ring&them.twice);
    danger+=std::max(0,3-escape)*10;
    // 桂打ちには合駒ができない。自陣の利きが届かない王手地点を数える。
    if (s.stock[side^1][Knight]) {
        Bits fork=attacks(piece(side,Knight),s.king[side],occupied)&~occupied&~us.guards;
        danger+=17*count(fork);
    }
    if (s.stock[side^1][Gold] || s.stock[side^1][Silver])
        danger+=25*count(breach&~occupied);
    int phase=std::min(12,them.pressure);
    return value+defense-danger*(8+phase)/8;
}
}

/// 駒得と両玉の安全度、攻め駒の働きを手番側から見た歩100点の尺度で返す。
int evaluate(const State& s) {
    Force us=survey(s,s.turn), them=survey(s,s.turn^1);
    int value=us.score-them.score+relations(s,s.turn,us,them)-relations(s,s.turn^1,them,us);
    return std::clamp(value+16+std::min(us.pressure,12)*2,1-MateBound,MateBound-1);
}
}
