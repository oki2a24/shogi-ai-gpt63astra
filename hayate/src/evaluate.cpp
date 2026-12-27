#include "evaluate.h"
#include "weights.h"
#include "features.h"
#include <algorithm>
#include <array>
namespace hayate {
namespace {
using namespace learn;
static_assert(std::size(weights)==Dim);

/// 玉位置と駒の位置で、評価に用いる重みを起動時に引き直す。
struct Relative {
    int16_t home[2][82][81][16]{},invade[2][82][81][16]{};
    /// 片玉の局面では存在しない玉からの寄与だけを省く。
    Relative(){
        for(int c=0;c<2;c++)for(int k=0;k<=None;k++)for(int i=0;i<81;i++){
            for(int t=P;t<=D;t++){
                auto& value=home[c][k][i][t];
                value=weights[Area*t+square(view(i,c))];
                if(k==None||t==K)continue;
                int index=Area*t+relation(c,k,i);
                value+=weights[Self+index];
                invade[c][k][i][t]=weights[Enemy+index];
            }
        }
    }
};
const Relative relative;

constexpr int absdiff(int x,int y){return x>=y?x-y:y-x;}
constexpr auto geom=[]{
    struct Geometry {
        uint8_t dist[82][81];
        int16_t square[16][81];
        Set radius[82];
        Set forward[2][82];
    } g{};
    for(int i=0;i<81;i++){
        int r=i/9,x=i%9,w=absdiff(4,x);
        for(int k=0;k<=81;k++){
            int d=k==81?9:std::max(absdiff(r,k/9),absdiff(x,k%9));
            g.dist[k][i]=d;
            if(d<=2)g.radius[k]|=one(i);
            if(d==1 && r!=k/9)g.forward[r>k/9][k]|=one(i);
        }
        for(int t=1;t<16;t++)g.square[t][i]=BoardValue[t];
        constexpr int rank[]={183,155,123,18,-63,-76,-34,10,0};
        constexpr int file[]={-66,-27,10,39,22};
        g.square[K][i]=rank[r]+(r>=5?file[w]:0);
        g.square[N][i]+=(r==8?-25:r<=3?-17:6)-3*w;
        g.square[L][i]+=(r==8?-6:0);
        g.square[S][i]+=(r==8?-28:2)-3*w;
        g.square[G][i]+=(r==8?-12:0)-2*w;
        g.square[R][i]-=21;
        g.square[B][i]-=18;
        g.square[H][i]-=24;
        g.square[D][i]-=28;
    }
    return g;
}();

/// 玉以外の利き、複数の利き、敵陣への大駒の利きを区別する。
struct Activity {
    Set cover=0,twice=0,pawns=0,gate=0,ring=0;
    int score=0,force=0,adjustment=0,tempo=0;
};
constexpr int coverWeight[]={0,0,2,2,21,27,5,0,0,7,7,7,8,0,10,3};
constexpr int raidWeight[]={0,0,3,7,11,10,2,4,0,26,21,21,21,0,13,18};
constexpr int freedom[]={0,0,2,7,4,2,6,5,0,4,4,4,4,0,5,5};

Activity survey(const Position& p,int us){
    Activity a;
    int ours=p.king[us],enemy=p.king[us^1];
    auto stock=p.hand[us];
    Set team=p.side[us],occ=p.occ(),pawns=p.pieces(us,P);
    if(ours!=None){
        a.ring=attack(K,ours,0);
        a.score=geom.square[K][view(ours,us)];
    }
    for(int t=P;t<=R;t++)if(stock[t]){
        a.score+=InHand[t]*stock[t];
        a.adjustment+=weights[Stock+t]+(stock[t]-1)*weights[Stock+8+t];
        a.tempo+=weights[Stock+16+t];
    }
    const auto& protection=relative.home[us][ours];
    const auto& pressure=relative.invade[us][enemy];
    Set all=pawns|p.pieces(us,K);
    while(all){
        int i=take(all),t=type(p.cell[i]);
        a.adjustment+=protection[i][t]+pressure[i][t];
    }
    a.score+=22*(stock[P]>0)+16*(stock[G]>0)+13*(stock[N]>0)+10*(stock[S]>0);
    a.force=stock[L]+2*stock[N]+3*stock[S]+4*stock[G]+3*stock[B]+5*stock[R];
    a.cover=a.pawns=us?(pawns<<9)&Full:pawns>>9;
    Set advanced=us?Full^(one(45)-1):one(36)-1;
    a.score+=count(pawns)*100+16*count(pawns&advanced)+38*count(pawns&Camp[us]);
    Set remaining=team&~(pawns|p.units[K]);
    while(remaining){
        int at=take(remaining),pc=p.cell[at],t=type(pc);
        Set reach=attack(pc,at,occ),free=reach&~team;
        a.adjustment+=protection[at][t]+pressure[at][t];
        a.twice|=reach&a.cover;
        a.cover|=reach;
        a.score+=geom.square[t][view(at,us)]+count(free)*freedom[t];
        a.score+=std::max(0,4-geom.dist[ours][at])*coverWeight[t]
                +std::max(0,5-geom.dist[enemy][at])*raidWeight[t];
        if(t==R||t==B)a.gate|=free&Camp[us];
        if(t>K)a.force+=t>=H?4:2;
    }
    return a;
}

// 玉の利きは駒の支えにはなるが、玉頭への打ち込みを防ぐ利きとは区別する。
int relations(const Position& p,int c,const Activity& a,const Activity& b,bool trained){
    Set ours=p.side[c],occ=p.occ(),their=b.cover|b.ring,guard=a.cover|a.ring;
    Set officers=ours&~(p.units[P]|p.units[L]|p.units[K]);
    Set exposed=officers&their&~guard;
    int score=a.score;
    if(trained){
        Set hit=ours&their&~p.units[K];
        int marked=0;
        while(hit){
            int at=take(hit),t=type(p.cell[at]);
            int j=Attack+t*8+4*(p.turn==c)+2*bool(one(at)&guard)+bool(one(at)&b.pawns);
            marked+=weights[j];
        }
        score+=a.adjustment+marked;
    }
    score+=10*count(officers&guard)+3*count(p.units[P]&ours&guard);
    score+=4*count(a.cover&~occ&~their)+55*bool(a.gate&~their);
    score-=count(exposed)*(c==p.turn?49:110)+55*count(b.pawns&officers);
    score-=26*count((p.units[B]|p.units[R]|p.units[H]|p.units[D])&ours&their);
    int k=p.king[c];
    if(k==None)return score;
    auto hand=p.hand[1-c];
    Set fence=ours&(p.units[G]|p.units[S])&geom.radius[k];
    score+=23*count(fence)+15*count(fence&a.cover);
    score+=14*count(a.ring&a.cover)+6*count(a.ring&a.twice);
    Set front=geom.forward[c][k];
    if(front&ours&p.units[P])score+=14;
    int head=k+(c?9:-9);
    if(head>=0&&head<81&&p.cell[head]==man(P,c))score+=hand[R]?30:12;

    Set invasion=a.ring&b.cover;
    Set contact=invasion&~a.cover;
    int escape=count(a.ring&~ours&~their);
    int risk=21*count(invasion)+25*count(contact)+15*count(a.ring&b.twice);
    risk+=11*std::max(0,3-escape)+10*count(front&b.cover);
    if(hand[G]||hand[S])risk+=32*count(contact&~occ);
    if(hand[N])risk+=20*count(attack(man(N,c),k,0)&~occ&~a.cover);
    if(hand[R])risk+=7*count(attack(R,k,occ)&~occ&~a.cover);
    if(hand[B])risk+=4*count(attack(B,k,occ)&~occ&~a.cover);
    return score-risk*(12+std::min(19,b.force))/12;
}

int estimate(const Position& p,bool trained){
    int us=p.turn;
    Activity ours=survey(p,us),theirs=survey(p,us^1);
    int value=relations(p,us,ours,theirs,trained)-relations(p,us^1,theirs,ours,trained);
    if(trained)value+=weights[Tempo]+ours.tempo+theirs.tempo;
    return std::clamp(value+16+2*std::min(ours.force,12),-28600,28600);
}
}

int evaluateBase(const Position& p){return estimate(p,false);}
int evaluate(const Position& p){return estimate(p,true);}
}
