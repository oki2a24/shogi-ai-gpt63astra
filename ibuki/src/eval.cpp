#include "eval.hpp"
#include <cmath>
namespace ibuki {
namespace {
/// 玉を除く利きと重なりを区別し、玉だけで守る地点を数える。
struct Cover{
    Bits all=0,twice=0,pawn=0,minor=0,heavy=0;
    int force=0,score=0;
    /// 同一駒の利きの重複を避けて一枚ずつ加える。
    void add(Bits x){
        twice|=all&x;
        all|=x;
    }
};

int distance(int a,int b){
    return std::max(std::abs(file(a)-file(b)),std::abs(rank(a)-rank(b)));
}
int position[82][82][15],advance[82][82][15];
const bool init=[]{
    for(int a=0;a<=81;a++) for(int s=0;s<81;s++){
        int d=a==81?8:distance(s,a),x=std::abs(file(s)-4),r=rank(s);
        for(int t=P;t<=Dragon;t++){
            int home=value[t],attack=0;
            if(t==K) home=7*x-15*std::abs(r-7);
            if(t==P) home+=3*(6-r)+(r<4?8*(4-r):0);
            if(t==G||t==S) home+=12*std::max(0,5-d)+(d==1?17:0)+(r<7?7:0);
            if(t==L||t==N) home+=(r<8?9:0)-3*x;
            if(t==R||t==B) home+=r<4?18:0;
            if(t!=K){
                int unit=t>=Tokin?16:t==P?4:t==G||t==S?8:6;
                attack+=unit*std::max(0,5-d);
                if(t>=Tokin) attack+=std::max(0,5-r)*5;
            }
            position[a][s][t]=home;
            advance[a][s][t]=attack;
        }
    }
    return true;
}();

Cover examine(const Board& b,int c){
    Cover u;
    Bits own=b.side[c],occ=b.occ();
    int home=b.king[c]==None?None:orient(c,b.king[c]);
    int opp=b.king[1-c]==None?None:orient(c,b.king[1-c]);
    u.pawn=u.minor=u.all=pawns(c,own&b.type[P]);
    Bits pieces=own;
    while(pieces){
        int s=pop(pieces),t=b.at(s),z=orient(c,s);
        u.score+=position[home][z][t]+advance[opp][z][t];
        if(t==P||t==K) continue;
        Bits reachSet=reach(b.sq[s],s,occ);
        u.add(reachSet);
        if(t==B||t==R||t>=Horse){
            u.heavy|=reachSet;
            u.score+=4*count(reachSet&~own)+5*count(reachSet&camp(c));
        }else if(t<G) u.minor|=reachSet;
        if(t>=Tokin) u.force+=1+(t>=Horse);
    }
    for(int t=P;t<=G;t++) if(int n=b.hand[c][t]){
        u.score+=held[t]*n;
        u.force+=t==P?1:n*(1+(t>=S));
    }
    return u;
}

int pressure(const Board& b,int c,const Cover& us,const Cover& them){
    int k=b.king[1-c],d=1-c;
    Bits ring=step[K][k],own=b.side[c],enemy=b.side[d],free=full&~b.occ();
    Bits safe=us.all&~them.all,foothold=us.twice&~them.twice;
    int force=std::min(8,us.force),v=us.score;
    int attack=9*count(ring&us.all)+17*count(ring&safe)+11*count(ring&foothold)
         +4*count(near[k]&safe)-7*count(ring&~(enemy|us.all))
         -6*count(ring&them.all)-5*count(ring&them.twice);
    Bits holes=ring&free&~them.all;
    if(b.hand[c][G]) attack+=6*count(holes&step[16*d+G][k])+23*count(holes&us.all&step[16*d+G][k]);
    if(b.hand[c][S]) attack+=5*count(holes&step[16*d+S][k])+17*count(holes&us.all&step[16*d+S][k]);
    if(b.hand[c][N]) attack+=14*count(step[16*d+N][k]&free&~them.all);
    v+=attack*(6+force)/9;
    v+=3*count(safe)+3*count(safe&camp(c))+3*count(us.twice);
    v+=4*count(us.all&own)+6*count(us.all&own&~b.type[P]);
    Bits hanging=enemy&us.all&~(them.all|ring);
    v+=(c==b.turn?18:9)*count(hanging);
    v+=17*count(us.pawn&enemy&~b.type[P]);
    v+=28*count((us.minor|hanging)&enemy&(b.type[B]|b.type[R]|b.type[Horse]|b.type[Dragon]));
    return v;
}
}
int evaluate(const Board& b){
    int c=b.turn;
    auto us=examine(b,c),them=examine(b,1-c);
    return std::clamp(pressure(b,c,us,them)-pressure(b,1-c,them,us)+22,-24000,24000);
}
}
