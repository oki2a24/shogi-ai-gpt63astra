#include "learn.hpp"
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
constexpr int weights[Features]={
#include "weights.inc"
};
// 1～10 手番、20～699 配置、700～3669 玉との相対位置。
int absolute(int s,int t){
    return 20+t*45+rank(s)*5+std::min(file(s),8-file(s));
}
int relation(int s,int t,int k,bool enemy){
    int dx=std::min(6,std::abs(file(s)-file(k)));
    int dy=std::clamp(rank(s)-rank(k),-6,6)+6;
    return 700+int(enemy)*1500+t*91+dx*13+dy;
}
int16_t learnedHome[82][82][15],learnedAttack[82][82][15];
uint8_t ringGroup[2][82][81];
int position[82][82][15],advance[82][82][15];
const bool init=[]{
    for(int a=0;a<=81;a++) for(int s=0;s<81;s++){
        int d=a==81?8:distance(s,a),x=std::abs(file(s)-4),r=rank(s);
        for(int c:{0,1}) if(d==1){
            int y=(rank(s)-rank(a))*(c?-1:1)+1;
            ringGroup[c][a][s]=2*y+(file(s)!=file(a));
        }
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
            learnedHome[a][s][t]=home+weights[absolute(s,t)]+(a==None?0:weights[relation(s,t,a,false)]);
            learnedAttack[a][s][t]=attack+(a==None?0:weights[relation(s,t,a,true)]);
            advance[a][s][t]=attack;
        }
    }
    return true;
}();

template<bool Learned=false>
Cover examine(const Board& b,int c){
    Cover u;
    Bits own=b.side[c],occ=b.occ();
    int home=b.king[c]==None?None:orient(c,b.king[c]);
    int opp=b.king[1-c]==None?None:orient(c,b.king[1-c]);
    u.pawn=u.minor=u.all=pawns(c,own&b.type[P]);
    Bits pieces=own;
    while(pieces){
        int s=pop(pieces),t=b.at(s),z=orient(c,s);
        if constexpr(Learned) u.score+=learnedHome[home][z][t]+learnedAttack[opp][z][t];
        else u.score+=position[home][z][t]+advance[opp][z][t];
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
// 盤上駒に対する攻撃の強さと、味方の支えを同時に見る。
inline int status(const Cover& us,const Cover& them,Bits x,int t,bool turn){
    int def=(bool(us.all&x)+bool(us.twice&x));
    int attack=(them.pawn&x)?5:(them.minor&x)?4:(them.twice&x)?3:
               (them.heavy&x)?2:bool(them.all&x);
    return 3800+((t*2+turn)*3+def)*6+attack;
}
template<bool Collect>
int adjustment(const Board& b,int c,const Cover& us,const Cover& them,Sample* sample){
    int correction=0,sign=(c==b.turn?1:-1);
    auto use=[&](int f){
        if constexpr(Collect) sample->terms.push_back(sign*f);
        else correction+=weights[f];
    };
    int home=b.king[c]==None?None:orient(c,b.king[c]);
    int k=b.king[1-c],opp=k==None?None:orient(c,k);
    Bits own=b.side[c],enemy=b.side[1-c],pieces=own;
    while(pieces){
        int s=pop(pieces),z=orient(c,s),t=b.at(s);
        if constexpr(Collect){
            use(absolute(z,t));
            if(home!=None) use(relation(z,t,home,false));
            if(opp!=None) use(relation(z,t,opp,true));

        }
        if(t!=K) use(status(us,them,bit(s),t,c==b.turn));
    }
    int stage=std::min(3,us.force/2);
    if(c==b.turn) use(1+std::min(8,us.force+them.force));
    for(int t=P;t<=G;t++) if(int n=b.hand[c][t]){
        use(4400+t*20+n);
        use(4600+t*8+2*stage+(b.turn==c));
    }
    // 玉の隣接マスを前方、左右、後方に分類。味方と敵の占有も区別する。
    Bits ring=step[K][k],r=ring,empty=full&~b.occ();
    while(r){
        int s=pop(r);
        Bits x=bit(s);
        int direction=ringGroup[c][k][s];
        int occupied=bool(x&own)+2*bool(x&enemy);
        int our=bool(x&us.all)+bool(x&us.twice);
        int their=bool(x&them.all)+bool(x&them.twice);
        use(4700+(((stage*6+direction)*3+occupied)*3+our)*3+their);
    }
    Bits safe=us.all&~them.all;
    int offset=5400+stage*240;
    use(offset+count(ring&~(us.all|enemy)));
    use(offset+10+count(ring&us.all));
    use(offset+20+count(ring&safe));
    use(offset+30+count(ring&us.twice));
    use(offset+40+count(ring&them.twice));
    use(offset+50+count(near[k]&safe));
    use(offset+80+count(near[k]&them.all));
    use(offset+110+count(near[k]&us.twice));
    use(offset+140+count(near[k]&us.all));
    use(offset+170+count(near[k]&own));
    use(offset+200+count(near[k]&enemy));
    // 持駒ごとの安全な王手地点。玉以外の守りと、攻方の支えの有無を分ける。
    Bits holes=empty&~them.all;
    for(int t:{G,S,N}) if(b.hand[c][t]){
        Bits targets=step[16*(1-c)+t][k]&holes;
        use(6400+((t*2+(c==b.turn))*7+count(targets))*7+count(targets&us.all));
    }
    use(7300+count(us.all));
    use(7400+count(us.twice));
    use(7500+count(safe));
    use(7600+count(us.all&own));
    use(7700+count(us.heavy&~own));
    use(7800+count(us.all&camp(c)));
    use(7900+count(us.all&enemy)+50*(c==b.turn));
    use(8000+count(safe&enemy)+50*(c==b.turn));
    // 支えられた駒打ちの候補が複数あるときの危険度を手駒の組合せと結びつける。
    int stock=bool(b.hand[c][G])+2*bool(b.hand[c][S])+4*bool(b.hand[c][N])
            +8*bool(b.hand[c][R])+16*bool(b.hand[c][B]);
    use(8100+stock*18+9*(c==b.turn)+count(safe&ring&empty));
    return correction;
}
// 現在の利きから詰みそうな駒打ちだけ試し、最後は全ての合法応手で確定する。
Move finishDrop(const Board& b,const Cover& us){
    int c=b.turn,k=b.king[1-c];
    const auto& h=b.hand[c];
    if(!(h[G]|h[S]|h[N]|h[B]|h[R]|h[L])||k==None) return 0;
    Bits ring=step[K][k];
    Bits open=ring&~(us.all|b.side[1-c]);
    Bits contact=ring&us.all&~b.occ();
    if(!contact&&!h[N]) return 0;
    for(int t:{G,R,S,B,N,L}) if(h[t]){
        Bits target=reach((1-c)*16+t,k,b.occ())&(t==N?full&~b.occ():contact);
        while(target){
            int s=pop(target);
            if(open&~reach(16*c+t,s,b.occ()^bit(k))) continue;
            Move m=make(81+t,s);
            Moves replies;
            legal(play(b,m),replies,bit(s),false);
            if(!replies.n) return m;
        }
    }
    return 0;
}
int base(const Board& b,const Cover& us,const Cover& them){
    return pressure(b,b.turn,us,them)-pressure(b,1-b.turn,them,us)+22;
}
}
int weight(int feature){return weights[feature];}
Sample features(const Board& b){
    int c=b.turn;
    auto us=examine(b,c),them=examine(b,1-c);
    Sample out{base(b,us,them),{}};
    out.terms.reserve(256);
    adjustment<true>(b,c,us,them,&out);
    adjustment<true>(b,1-c,them,us,&out);
    return out;
}
int evaluate(const Board& b,Move* mate){
    int c=b.turn;
    auto us=examine<true>(b,c),them=examine<true>(b,1-c);
    if(mate) *mate=finishDrop(b,us);
    int score=base(b,us,them)+adjustment<false>(b,c,us,them,nullptr)-adjustment<false>(b,1-c,them,us,nullptr);
    return std::clamp(score,-24000,24000);
}
}
