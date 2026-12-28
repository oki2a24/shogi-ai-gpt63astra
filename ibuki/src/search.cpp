#include "search.hpp"
#include "adjust.hpp"
#include <array>
#include <cmath>
#include <cstring>
namespace ibuki {
int repetition(const Board& b,const History& h,int floor){
    int end=int(h.size()),times=1;
    for(int i=end-4;i>=floor;i-=2){
        if(h[i].key!=b.key||++times<4) continue;
        bool us=true,them=true;
        for(int j=i;j<end;j+=2){
            us&=h[j+1].check;
            them&=h[j].check;
        }
        return us?-1:them?1:0;
    }
    return Fresh;
}

namespace {
constexpr int Inf=32000,Max=112,Actions=15*81;
enum Bound{Lower=1,Upper=2,Exact=3};
/// 64バイト当たり4項目。詰みの点数は局面からの距離で記録する。
struct Slot{
    U64 key;
    Move action;
    int16_t score;
    uint8_t height,age,kind;
};
static_assert(sizeof(Slot)==16);
struct alignas(64) Bucket{Slot group[4];};
/// 深さ別に再利用する候補、履歴、主変化。大きな配列をスタックに置かない。
struct Frame{
    Moves moves;
    int order[768],see[768],previous,staticScore,length;
    Move killer[2],pv[Max+1];
    bool sensitive;
};
/// 着地点の候補と、開き王手になり得る移動元を集める。
struct Checks{
    Bits dest[15],discover=0;
    /// 相手玉から逆に各駒の移動方向をたどる。
    Checks(const Board& b,bool needed){
        if(!needed) return;
        int k=b.king[1-b.turn],e=16*(1-b.turn);
        for(int t:{P,N,S,G,K}) dest[t]=step[e+t][k];
        dest[Tokin]=dest[PL]=dest[PN]=dest[PS]=dest[G];
        dest[R]=ray[0][k]|ray[1][k]|ray[4][k]|ray[5][k];
        dest[B]=ray[2][k]|ray[3][k]|ray[6][k]|ray[7][k];
        dest[L]=ray[b.turn?5:1][k];
        dest[Horse]=dest[B]|dest[K];
        dest[Dragon]=dest[R]|dest[K];
        Bits x=b.side[b.turn]&((dest[R]&(b.type[R]|b.type[Dragon]))|
               (dest[B]&(b.type[B]|b.type[Horse]))|(dest[L]&b.type[L]));
        while(x){
            Bits oc=between[k][pop(x)]&b.occ();
            if(!(oc&(oc-1))) discover|=oc;
        }
    }
    /// 偽陽性を許し、最終的な王手は着手後に判定する。
    bool possible(Move m,int t)const{
        return (bit(dst(m))&dest[t])||(!drop(m)&&(bit(src(m))&discover));
    }
};
int storing(int s,int ply){return s>30000?s+ply:s< -30000?s-ply:s;}
int id(const Board& b,Move m){return b.placed(m)*81+dst(m);}
int reduce[80][768];
const bool ready=[]{
    for(int d=1;d<80;d++) for(int i=1;i<768;i++)
        reduce[d][i]=int(0.65+std::log(d)*std::log(i)/2.15);
    return true;
}();
void train(int16_t& h,int delta){
    h+=delta-h*std::abs(delta)/16384;
}
}

// 交互に最も安い駒で取り返し、どこで交換を止めるかを末端から決める。
int exchange(const Board& b,Move m){
    int cost[42]={benefit(b,m)},n=0,z=dst(m),piece=b.placed(m),c=1-b.turn;
    Bits occ=b.occ();
    if(!drop(m)) occ^=bit(src(m));
    while(true){
        Bits a=attackers(b,c,z,occ);
        if(!a) break;
        int t=0;
        for(int u:{P,L,N,Tokin,S,PL,PN,PS,G,B,R,Horse,Dragon,K})
            if(a&b.type[u]){t=u;break;}
        int s=first(a&b.type[t]);
        bool promote=t<=R&&((bit(z)|bit(s))&camp(c));
        int after=t+promote*8;
        cost[n+1]=gain(piece)+value[after]-value[t]-cost[n];
        ++n;
        if(std::max(-cost[n-1],cost[n])<0) break;
        occ^=bit(s); piece=after; c^=1;
    }
    while(n){cost[n-1]=std::min(cost[n-1],-cost[n]);--n;}
    return cost[0];
}

/// ヒープ上に探索スタックと履歴表をまとめ、反復間で再利用する。
struct Search::Data{
    Feedback feedback;
    std::vector<Bucket> tt;
    struct Cached{U64 key;int score;Move mate;};
    Cached cache[65536]{};
    uint8_t age=0;
    int16_t hist[2][16384]{},follow[Actions][Actions]{};
    Frame stack[Max+2]{};
    History trail;
    unsigned seen[8192]{};
    U64 nodes=0;
    bool stopped=false;
    const Limits* limits=nullptr;
    const std::vector<Move>* restrict=nullptr;

    /// 以前の着手と現在の候補との組合せを二手前まで参照する。
    int rating(int ply,const Board& b,Move m,int a)const{
        int n=hist[b.turn][m&16383];
        if(ply>=1) n+=follow[stack[ply-1].previous][a];
        if(ply>=2) n+=follow[stack[ply-2].previous][a]/2;
        return n;
    }
    /// 打ち切りに寄与した手を強め、先に読んだ失敗手を弱める。
    void reward(int ply,const Board& b,Move m,int amount){
        int a=id(b,m);
        train(hist[b.turn][m&16383],amount);
        for(int i=1;i<=2&&i<=ply;i++){
            int prev=stack[ply-i].previous;
            if(prev) train(follow[prev][a],amount);
        }
    }
    /// 経路依存の反復を先に判定し、通常探索と静止探索を同じ窓で接続する。
    int visit(const Board& b,Bits check,int d,int alpha,int beta,int ply,int floor,bool allowPass){
        Frame& f=stack[ply];
        f.length=0; f.sensitive=false; f.previous=0;
        if(nodes>=limits->nodes||(!(nodes&63)&&limits->halt&&limits->halt())){
            stopped=true;return 0;
        }
        ++nodes;
        if(ply>=Max) return evaluate(b);
        int c=b.turn,slot=(b.key>>16)&8191;
        if(ply&&seen[slot]>=3){
            int cycle=repetition(b,trail,floor);
            if(cycle!=Fresh){f.sensitive=true;return cycle*(Mate-ply);}
        }
        if(ply&&declare(b)) return Mate-ply;
        bool pv=beta-alpha>1,q=d<=0;
        alpha=std::max(alpha,ply-Mate);
        beta=std::min(beta,Mate-ply-1);
        if(alpha>=beta) return alpha;
        int low=alpha;
        Bucket& bucket=tt[(b.key>>1)&(tt.size()-1)];
        Slot* store=&bucket.group[0];
        Move hash=0;
        int replace=1000;
        bool limited=!ply&&!restrict->empty();
        for(auto& h:bucket.group){
            if(h.key==b.key&&h.kind){
                store=&h;hash=h.action;
                int v=storing(h.score,-ply);
                if(!pv&&ply&&h.height>=d&&
                  ((h.kind&Lower&&v>=beta)||(h.kind&Upper&&v<=alpha)||h.kind==Exact))
                    return v;
                break;
            }
            int utility=h.kind?h.height-4*uint8_t(age-h.age)+(h.kind==Exact)*2:-2000;
            if(utility<replace){replace=utility;store=&h;}
        }
        int raw=0,eval=-Inf,best=-Inf;
        f.staticScore=-Inf;
        bool improving=false,threat=false;
        Move danger=0;
        if(!check){
            Cached& old=cache[b.key>>48];
            if(old.key!=b.key||!b.key){
                old.key=b.key;
                old.score=evaluate(b,&old.mate);
            }
            if(old.mate&&!limited){
                f.length=1;f.pv[0]=old.mate;
                return Mate-ply-1;
            }
            raw=old.score;
            eval=f.staticScore=raw+feedback.read(b);
            improving=ply>=2&&eval>stack[ply-2].staticScore;
            if(q){
                if(eval>=beta) return eval;
                best=eval;
                alpha=std::max(alpha,eval);
            }else if(!pv&&std::abs(beta)<29000){
                if(d<=6&&eval-105*d+35*improving>=beta) return eval;
                if(d<=2&&eval+320*d<alpha){
                    int v=visit(b,check,0,alpha,beta,ply,floor,false);
                    if(v<=alpha||stopped) return v;
                    f.length=0; f.previous=0;
                }
                if(allowPass&&d>=3&&eval>=beta){
                    Board pass=b; pass.key^=1;pass.turn^=1;
                    int r=3+d/4+std::min(3,(eval-beta)/220);
                    int val=-visit(pass,0,d-r,-beta,1-beta,ply+1,int(trail.size()),false);
                    if(stopped) return 0;
                    if(val>=beta&&val<30000) return val;
                    threat=val< -29000;
                    danger=stack[ply+1].length?stack[ply+1].pv[0]:0;
                }
            }
        }
        if(!hash&&!check&&!q&&d>=6) --d;
        Moves& list=f.moves; list.n=0;
        if(limited) for(auto m:*restrict) list.push(m);
        else legal(b,list,check,q);
        if(!list.n) return q&&!check?best:ply-Mate;
        Checks hints(b,!q||check);
        int used=0;
        for(int i=0;i<list.n;i++){
            Move m=list.v[i];
            int z=dst(m),t=b.placed(m),capt=b.at(z);
            bool noisy=capt||plus(m);
            if(ply&&!check&&!drop(m)&&!plus(m)&&(t==P||t==B||t==R)
               &&((bit(z)|bit(src(m)))&camp(c))) continue;
            int points=0,see=0;
            if(noisy){
                int profit=benefit(b,m);
                if(!check&&q&&profit+eval+115<alpha) continue;
                if(profit<gain(t)) see=exchange(b,m);
                if(q&&!check&&see<0) continue;
                points=(see<0?-110000:120000)+12*profit-gain(t);
            }else{
                points=rating(ply,b,m,81*t+z);
                if(m==f.killer[0]) points+=70000;
                else if(m==f.killer[1]) points+=55000;
                if(hints.possible(m,t)) points+=drop(m)?4500:2100;
                if(danger&&dst(danger)==z) points+=9000;
            }
            if(hash==m) points=500000;
            list.v[used]=m;f.order[used]=points;f.see[used]=see;
            ++used;
        }
        int searched=0,quiets=0,failed=0;
        Move bestMove=0;
        Move tried[64];
        trail.push_back({b.key,bool(check)});++seen[slot];
        for(int i=0;i<used;i++){
            int hi=f.order[i];
            for(int j=i+1;j<used;j++) hi=std::max(hi,f.order[j]);
            int j=i;
            while(f.order[j]!=hi) ++j;
            std::swap(list.v[i],list.v[j]);std::swap(f.order[i],f.order[j]);std::swap(f.see[i],f.see[j]);
            Move m=list.v[i];
            int z=dst(m),a=id(b,m);
            bool quiet=!b.at(z)&&!plus(m);
            int past=quiet?rating(ply,b,m,a):0;
            bool canSkip=ply&&searched&&!q&&!check&&!threat&&best> -29000;
            if(canSkip&&!hints.possible(m,a/81)){
                if(quiet){
                    if(!pv&&d<=7&&quiets>=(3+d*d)*(improving?2:1)) continue;
                    if(!pv&&d<=3&&eval+110+130*d+past/70<=alpha) continue;
                    if(d<=4&&past< -4500*d) continue;
                    if(d<=5&&past<3000&&exchange(b,m)< -65*d) continue;
                }else if(d<=4&&f.see[i]< -100*d) continue;
            }
            Board child=play(b,m);
            Bits gives=checkers(child);
            bool ext=!q&&ply<64&&((check&&list.n==1)||
                (gives&&(quiet?exchange(b,m)>=0:f.see[i]>=0))||
                (ply&&pv&&b.at(z)&&stack[ply-1].previous%81==z&&d<=4));
            int next=q?0:d-1+ext;
            f.previous=a;
            auto descend=[&](int h,int lo,int high){
                int v=-visit(child,gives,h,-high,-lo,ply+1,floor,true);
                f.sensitive|=stack[ply+1].sensitive;
                return v;
            };
            int v;
            if(!searched) v=descend(next,alpha,beta);
            else{
                int r=0;
                if(d>=3&&searched>=2&&!gives&&!threat&&(!check||quiet)){
                    r=reduction(reduce[std::min(d,79)][searched+1],improving,pv,check);
                    if(!quiet) r-=2+(f.see[i]>=0);
                    else r-=std::clamp(past/4400,-2,3)+(hi>=50000);
                    r=std::clamp(r,0,std::max(0,next-1));
                }
                v=descend(next-r,alpha,alpha+1);
                if(!stopped&&v>alpha&&r) v=descend(next,alpha,alpha+1);
                if(!stopped&&pv&&v>alpha&&v<beta) v=descend(next,alpha,beta);
            }
            if(stopped) break;
            ++searched;
            if(v>best){best=v;bestMove=m;}
            if(v>alpha){
                alpha=v;f.pv[0]=m;f.length=1;
                if(pv){
                    Frame& g=stack[ply+1];
                    std::copy_n(g.pv,g.length,f.pv+1);
                    f.length+=g.length;
                }
                if(v>=beta){
                    if(!q&&quiet){
                        int bonus=std::min(2000,50*d*d+60*d);
                        reward(ply,b,m,bonus);
                        if(f.killer[0]!=m){f.killer[1]=f.killer[0];f.killer[0]=m;}
                        for(int x=0;x<failed;x++) reward(ply,b,tried[x],-bonus/2);
                    }
                    break;
                }
            }
            if(quiet){++quiets;if(failed<64) tried[failed++]=m;}
        }
        --seen[slot];trail.pop_back();
        if(stopped) return 0;
        if(!limited&&!f.sensitive&&!check&&!q&&std::abs(best)<24000&&bestMove&&
           !b.at(dst(bestMove))&&!plus(bestMove)&&
           (best>low||best<eval)&&(best<beta||best>eval)){
            feedback.record(b,best-raw,d);
        }
        if(!limited&&!f.sensitive&&(store->key!=b.key||store->height<=d+2||best>low)){
            store->key=b.key;store->age=age;store->height=std::max(0,d);
            store->score=storing(best,ply);
            store->action=bestMove;
            store->kind=best>=beta?Lower:best<=low?Upper:Exact;
        }
        return best;
    }
};

Search::Search(int mb):mem(std::make_unique<Data>()){
    mem->tt.resize(std::bit_floor(unsigned(std::clamp(mb,1,1024)))*16384);
}
Search::~Search()=default;
Result Search::run(const Board& b,const History& h,const Limits& l,const std::vector<Move>& root){
    Data& m=*mem;
    m.nodes=0;m.limits=&l;m.stopped=false;m.restrict=&root;
    m.trail=h;m.trail.reserve(h.size()+Max+1);
    std::fill_n(m.seen,8192,0);
    for(auto s:h) ++m.seen[(s.key>>16)&8191];
    ++m.age;
    Result r;
    Moves legalMoves;
    generate(b,legalMoves);
    if(!legalMoves.n){r.score=-Mate;return r;}
    r.line.push_back(root.empty()?legalMoves.v[0]:root[0]);
    for(int depth=1;depth<=std::min(l.depth,80);depth++){
        int delta=depth>=5?55:Inf;
        int low=std::max(-Inf,r.score-delta),high=std::min(Inf,r.score+delta),s;
        while(true){
            s=m.visit(b,checkers(b),depth,low,high,0,0,true);
            if(m.stopped||(s>low&&s<high)) break;
            delta=std::min(Inf*2,delta*2);
            if(s<=low) low=std::max(-Inf,s-delta);
            else high=std::min(Inf,s+delta);
        }
        if(m.stopped) break;
        auto& f=m.stack[0];
        if(f.length) r.line.assign(f.pv,f.pv+f.length);
        r.depth=depth;r.score=s;r.nodes=m.nodes;
        if((l.done&&l.done(r))||std::abs(s)>30000) break;
    }
    r.nodes=m.nodes;
    return r;
}
}
