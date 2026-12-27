#include "value.hpp"
#include <algorithm>
#include <cmath>

namespace dawn {
namespace {
/// 駒の位置と両玉の距離の項を分け、探索時の乗算を減らす。
struct Tables {
    int16_t home[32][82][81]{},away[32][82][81]{};
    Mask vicinity[82]{};
    /// 駒の働きを配置と玉からの距離に応じて数値化する。
    Tables() {
        constexpr int guard[]={0,2,1,1,9,1,0,13,0,4,4,4,4,5,3};
        constexpr int attack[]={0,3,1,3,6,3,3,4,0,13,11,11,10,9,10};
        for (int k=0;k<=81;++k) for (int s=0;s<81;++s) {
            int x=std::abs(k/9-s/9),y=std::abs(k%9-s%9);
            int d=k==None?10:std::max(x,y);
            if (d<=2) vicinity[k]|=bit(s);
            for (int c:{0,1}) for (int i=1;i<=Dragon;i++) {
                int r=rankOf(c,s),center=4-std::abs(s/9-4);
                int own=guard[i]*std::max(0,5-d);
                if (i==King) own+=r>=6?10*(4-center)-4*center:14*(6-r);
                if (i==Pawn) own+=(6-r)*(2+center)+(r<=2?18:0);
                if (i==Knight&&r==6) own+=14;
                if (i==Silver||i==Gold) own+=center*4;
                if (i==Rook||i==Dragon) own+=r<=2?62:0;
                if (i==Bishop||i==Horse) own+=center*3;
                int close=attack[i]*std::max(0,6-d);
                if (i==Knight&&d==2&&x==1&&rankOf(c,s)-rankOf(c,k)==2) close+=45;
                home[16*c+i][k][s]=own+material[i];
                away[16*c+i][k][s]=close;
            }
        }
    }
};
const Tables table;

/// 各陣営の利きと攻めに回せる戦力。
struct Control {
    Mask cover=0,twice=0,pawns=0,light=0,heavy=0;
    int force=0,score=0;
};

Control activity(const Board &b,int c) {
    Control a;
    Mask units=b.team[c],occ=b.occupied();
    int king=b.king[c],target=b.king[1-c];
    while (units) {
        int s=pop(units),code=b.sq[s],k=kind(code);
        a.score+=table.home[code][king][s]+table.away[code][target][s];
        if (k==King) continue;
        Mask area=reach(code,s,occ);
        a.twice|=a.cover&area;
        a.cover|=area;
        if (k==Pawn) a.pawns|=area;
        if (k<=Silver) a.light|=area;
        if (k==Bishop||k==Rook||k>=Horse) {
            a.heavy|=area;
            auto free=area&~b.team[c];
            a.score+=amount(free)*(k==Bishop||k==Horse?6:5)+7*amount(free&geo.zone[c]);
            if (k>=Horse) a.force+=2;
        }
        if (k>=Tokin&&k<=ProSilver) ++a.force;
    }
    for (int k=Pawn;k<=Gold;++k) {
        int n=b.hand[c][k];
        if (n) {
            a.score+=n*pocket[k]+(k==Pawn?42:20);
            a.force+=k==Pawn?1:k==Rook||k==Bishop?4:2;
        }
    }
    return a;
}

int pressure(const Board &b,int c,const Control &a,const Control &e) {
    int foe=c^1,t=b.king[foe];
    Mask ring=geo.step[King][t], zone=table.vicinity[t];
    Mask strong=(a.cover&~e.cover)|(a.twice&~e.twice);
    Mask weak=strong&b.team[foe]&~b.pieces[King];
    int score=amount(a.cover)*3+amount(a.twice)*2;
    score+=amount(strong&geo.zone[c])*4;
    score+=amount(a.cover&zone)*6+amount(strong&zone)*7;
    score+=amount(weak)*28+amount(weak&(b.bishops()|b.rooks()))*65;
    score+=amount(a.pawns&b.team[foe]&~b.pieces[Pawn])*42;
    score+=amount(a.light&b.team[foe]&(b.bishops()|b.rooks()))*35;
    score+=amount(a.heavy&zone)*8;
    if (t==None) return score;
    // 玉だけが守る地点と、複数の駒が侵入を支える地点を区別する。
    Mask gaps=ring&~(e.cover|b.occupied());
    int danger=22*amount(ring&a.cover)+33*amount(ring&strong)
               +24*amount(ring&a.twice)+10*amount(gaps)
               -14*amount(e.cover&ring)-11*amount(e.twice&ring)
               -12*amount(ring&~(a.cover|b.team[foe]));
    if (b.hand[c][Gold]||b.hand[c][Silver])
        danger+=52*amount(ring&strong&~b.occupied());
    if (b.hand[c][Knight]) {
        auto jump=geo.step[16*foe+Knight][t]&~b.occupied();
        danger+=18*amount(jump)+48*amount(jump&~e.cover);
    }
    if (b.hand[c][Rook]) danger+=14*amount(gaps);
    return score+danger*(7+std::min(a.force,14))/12;
}
}

int value(const Board &b) {
    Control us=activity(b,b.turn),them=activity(b,1-b.turn);
    int score=us.score-them.score+pressure(b,b.turn,us,them)-pressure(b,1-b.turn,them,us);
    return std::clamp(score+25,-25000,25000);
}
}
