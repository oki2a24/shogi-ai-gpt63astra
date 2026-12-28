#include "eval.hpp"
#include <cassert>
#include <cstdlib>
namespace nagi {
const int16_t weights[dimensions]={
#include "factors.inc"
};
namespace {
constexpr int xy=1,near=750,far=2300,stockId=3900,target=4070,mob=5000,
    defense=5300,air=7300,hole=8400,reach=9000,formation=9500,
    guard=11700,momentum=13200,scatter=13500;
int clip(int x,int m){return std::min(x,m);}
int rel(int x,int k){
    return std::clamp(x/9-k/9,-5,5)*6+30+clip(abs(x%9-k%9),5);
}
int basic(int p,int x,int own,int enemy){
    int u=abs(x%9-own%9),v=x/9-own/9;
    int a=std::max(u,abs(v)),d=std::max(abs(x%9-enemy%9),abs(x/9-enemy/9));
    int price=p==K?0:value[p];
    if(p==G||p==S) price+=std::max(0,5-a)*(p==G?14:9)+(a==1&&v<=0?13:0);
    if(p>=Tok||p==G||p==S) price+=std::max(0,5-d)*(p>=Tok?22:7);
    if(p==P) price+=std::min(6,6-x/9)*4+(a==2&&v<0?5:0);
    if(p==K) price+=8*abs(x%9-4)+6*std::min(7,x/9);
    if(p==N||p==S) price+=6*(8-x/9);
    if(p==R||p==B) price+=p==R?std::min(4,abs(x%9-own%9))*8:0;
    return price;
}
int index(int p,int x){return xy+45*p+x/9*5+std::min(x%9,8-x%9);}
struct Tables {
    int16_t me[81][16][81],you[81][16][81];
    Tables(){
        for(int k=0;k<81;k++) for(int p=1;p<=15;p++) for(int x=0;x<81;x++){
            me[k][p][x]=weights[index(p,x)]+weights[near+66*p+rel(x,k)]+basic(p,x,k,0);
            you[k][p][x]=weights[far+66*p+rel(x,k)]+basic(p,x,0,k)-basic(p,x,0,0);
        }
    }
};
const Tables tables;
struct Control {
    Mask once=0,twice=0,cheap=0,pawn=0;
    int phase=0;
};
int group(int p){return p>=Tok&&p<=PS?G:p==D?10:p==H?9:p;}
// 利きで候補を減らしても、詰みの確定には着手後の全応手を使う。
static Move finishNet(const Board& b,const Control& us,const Control& them){
    int s=b.turn,e=s^1,k=b.king[e];
    Mask o=occ(b),close=ring[k],air=close&~(us.once|b.side[e]);
    if(count(air)>4) return 0;
    auto wins=[&](Move m){
        Board next=b;
        play(next,m);
        Mask check=checkers(next);
        if(!check||threats(next,e,next.king[s],occ(next))) return false;
        Moves replies;
        generate(next,replies,check);
        return !replies.n;
    };
    Mask safe=close&~(o|them.once)&us.once;
    if(safe) for(int p:{G,S,R,B,L}) if(b.hand[s][p]){
        Mask t=safe&attacks(e,p,k,o)&canDrop[s][p];
        while(t){
            int x=pull(t);
            if(air&~attacks(s,p,x,o^bit(k))) continue;
            if(wins(put(p,x))) return put(p,x);
        }
    }
    if(!air&&b.hand[s][N]){
        Mask t=step[e][N][k]&~(o|them.once);
        while(t){
            int x=pull(t);
            if(wins(put(N,x))) return put(N,x);
        }
    }
    // 玉から離れた飛角も、間に打てる持駒がないときは候補になる。
    if(!(b.hand[e][P]|b.hand[e][L]|b.hand[e][S]|b.hand[e][G]|b.hand[e][R]|b.hand[e][B])){
        for(int p:{R,B}) if(b.hand[s][p]){
            Mask t=attacks(e,p,k,o)&~(o|close|them.once);
            while(t){
                int x=pull(t);
                if(air&~attacks(s,p,x,o^bit(k))) continue;
                if(wins(put(p,x))) return put(p,x);
            }
        }
    }
    // 王手駒自身が移動しても別の駒の利きが残る場所を調べる。
    Mask t=close&us.twice&~(them.once|b.side[s]);
    while(t){
        int x=pull(t);
        Mask src=threats(b,s,x,o)&~b.type[K];
        while(src){
            int y=pull(src),p=kind(b.sq[y]);
            Mask rest=o&~bit(y)&~bit(k);
            auto possible=[&](int h){
                Mask reach=attacks(s,h,x,rest);
                return (reach&bit(k))&&!(air&~reach);
            };
            Move m=move(y,x);
            if(p<K&&p!=G&&((bit(x)|bit(y))&zone[s])&&possible(p+8)&&wins(m|Plus))
                return m|Plus;
            if((p>K||(canDrop[s][p]&bit(x)))&&possible(p)&&wins(m)) return m;
        }
    }
    return 0;
}
template<bool learn>
int assess(const Board& b,Features* f,Move* finish=nullptr){
    Control c[2];
    int score=0;
    Mask o=occ(b);
    for(int s:{0,1}){
        const int sign=s==b.turn?1:-1;
        int sum=0;
        auto add=[&](int id){
            if constexpr(learn){assert(id>0&&id<dimensions&&f->n<576);f->ids[f->n++]=sign*id;}
            else sum+=weights[id];
        };
        int own=s?80-b.king[s]:b.king[s],enemy=s?80-b.king[s^1]:b.king[s^1];
        auto& a=c[s];
        Mask men=b.side[s];
        if constexpr(!learn){
            Mask walkers=men&b.type[P];
            men^=walkers;
            a.pawn=a.once=a.cheap=(s?walkers<<9:walkers>>9)&all;
            while(walkers){
                int x=pull(walkers),y=s?80-x:x;
                sum+=tables.me[own][P][y]+tables.you[enemy][P][y];
            }
        }
        while(men){
            int x=pull(men),p=kind(b.sq[x]),y=s?80-x:x;
            if constexpr(learn){
                sum+=basic(p,y,own,enemy);
                add(index(p,y));
                add(near+66*p+rel(y,own));
                add(far+66*p+rel(y,enemy));
            }else sum+=tables.me[own][p][y]+tables.you[enemy][p][y];
            if(p==K) continue;
            Mask reachSet=attacks(s,p,x,o);
            a.twice|=a.once&reachSet;
            a.once|=reachSet;
            if(p<=S) a.cheap|=reachSet;
            if(p==P) a.pawn|=reachSet;
            if(p==B||p==R||p==H||p==D||p==L){
                int n=count(reachSet&~b.side[s]);
                add(mob+group(p)*24+n);
                sum+=n*(p==L?2:p==R?4:6);
            }else if(p!=P&&!(reachSet&~b.side[s])) sum-=16;
            if(p>=Tok) a.phase+=p>=H?4:2;
            if(p!=P){
                // 自分から前方と横を見る。上下関係と隣接する守備の連鎖を区別する。
                Mask pairs=reachSet&ring[x]&b.side[s]&~b.type[K];
                while(pairs){
                    int t=pull(pairs),h=group(kind(b.sq[t]));
                    int shape=(x%9!=t%9)+2*(1+rank(s,t)-y/9);
                    add(formation+(group(p)*11+h)*6+shape);
                    if(p==S||p==G||p>=Tok) sum+=4;
                }
            }
        }
        for(int p=P;p<=R;p++) if(int n=b.hand[s][p]){
            sum+=pocket[p]*n;
            add(stockId+p*20+n);
            a.phase+=p==P?1:p<=N?2:p<=G?3:4;
        }
        int cover=count(a.once&~b.side[s]);
        int deep=count(a.once&zone[s]);
        add(reach+clip(cover,60));
        add(reach+70+clip(deep,27));
        add(reach+100+count(a.twice));
        sum+=cover*2+deep*5+count(a.twice)*3;
        if(sign>0){
            add(momentum+clip(a.phase,20));
            sum+=20+3*clip(a.phase,12);
        }
        score+=sign*sum;
    }
    for(int s:{0,1}){
        int sum=0,sign=s==b.turn?1:-1;
        auto add=[&](int id){
            if constexpr(learn){assert(id>0&&id<dimensions&&f->n<576);f->ids[f->n++]=sign*id;}
            else sum+=weights[id];
        };
        auto& a=c[s];auto& e=c[s^1];
        int k=b.king[s],phase=clip((e.phase+1)/3,4);
        Mask around=ring[k],cover=a.once|around;
        Mask men=(e.once|a.once)&b.side[s]&~b.type[K];
        while(men){
            int x=pull(men),p=kind(b.sq[x]);
            Mask t=bit(x);
            int atk=bool(e.once&t)+bool(e.twice&t);
            if(e.cheap&t) atk=3+bool(e.pawn&t);
            int def=bool(cover&t)+bool(a.twice&t);
            add(target+group(p)*40+20*(sign>0)+atk*3+def);
            if(!def) sum-=8+std::min(value[p]/9,93)*(sign>0?1:2);
            else if(atk==4&&p!=P) sum-=sign>0?18:51;
        }
        int escapes=count(around&~(e.once|b.side[s]|ring[b.king[s^1]]));
        int pressure=count(around&e.once)+count(around&e.twice)+count(around&e.once&~a.once);
        int alarm=clip(pressure,11);
        add(air+(phase*12+alarm)*9+escapes);
        int soldiers=(b.hand[s^1][G]>0)+2*(b.hand[s^1][S]>0)+4*(b.hand[s^1][N]>0)
                     +8*(b.hand[s^1][R]+b.hand[s^1][B]>0);
        add(guard+soldiers*81+9*escapes+count(around&~(a.once|o)));
        sum+=escapes*(4+phase*3)-pressure*(13+phase*5)-alarm*alarm*2;
        int front=rank(s,k);
        Mask t=around;
        while(t){
            int x=pull(t);
            Mask v=bit(x);
            int us=bool(v&a.once)+bool(v&a.twice);
            int them=bool(v&e.once)+bool(v&e.twice);
            int what=bool(o&v)+2*bool(b.side[s]&v)-bool(b.side[s]&b.type[P]&v);
            int dir=(front-rank(s,x)+1)*2+(x%9!=k%9);
            add(defense+(((phase*6+dir)*4+what)*3+us)*3+them);
            if(what==1) sum-=34;
            else if(what==3) sum+=11;
            if(us) sum+=6+phase;
        }
        for(int p:{G,S,N,R,B,L}) if(b.hand[s^1][p]){
            Mask spots=attacks(s,p,k,o)&~o&canDrop[s^1][p];
            int open=clip(count(spots&~a.once),5),sup=clip(count(spots&~a.once&e.once),5);
            add(hole+36*p+6*open+sup);
            sum-=open*(p==N?23:7)+sup*(p==B||p==R?16:32);
        }
        int exposed=count(b.side[s]&~cover);
        add(scatter+phase*40+clip(exposed,39));
        score+=sign*sum;
    }
    if(finish) *finish=finishNet(b,c[b.turn],c[b.turn^1]);
    return score;
}
}
int extract(const Board& b,Features& f){f.n=0;return assess<true>(b,&f);}
int evaluate(const Board& b,Move* finish){return std::clamp(assess<false>(b,nullptr,finish),-25000,25000);}
}
