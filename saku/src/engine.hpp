#pragma once
#include "value.hpp"
#include <cmath>
#include <cstring>
#include <memory>
#include <functional>
namespace sa {
constexpr int mate=31000,inf=32000,maxLine=108;
using History=std::vector<std::pair<U,bool>>;
inline auto mark(const Board& b){return std::make_pair(b.id,bool(check(b)));}
inline int repetition(const History& h,int start){
    int end=int(h.size())-1;
    int copies=1;
    for(int j=end-4;j>=start;j-=2){
        if(h[j].first!=h[end].first||++copies!=4)continue;
        bool us=true,them=true;
        for(int i=end;i>j;i-=2){us&=h[i-1].second;them&=h[i].second;}
        return us?-1:them?1:0;
    }
    return 2;
}
/// 一つのキャッシュ行に4局面。上界・下界、反復世代を最後のバイトに持つ。
struct Slot{
    U position;
    Move action;
    int16_t value,base;
    uint8_t depth,stamp;
};
static_assert(sizeof(Slot)==16);
using Path=std::array<Move,maxLine+2>;
/// 完了した反復の深さ、手番視点の値と主変化。
struct Analysis{int depth=0,score=0; Path pv{};};
/// 探索の一段。深い再帰でも大きな配列をスレッドのスタックに置かない。
struct Stage{
    Batch choices;
    Move quiet[640],cuts[2];
    int order[640],previous,plain;
    Path line;
};
/// 対局中の探索資源。対局間では作業用のメモリだけ再利用する。
struct Engine{
    std::vector<Slot> table;
    int mask,generation;
    int16_t route[2][88][81],link[1297][1297],snatch[16][81][16],change[2][4][16384];
    Stage rows[maxLine+8];
    History history;
    int64_t nodes,quota;
    bool abort;
    std::vector<Move> root;
    std::function<bool()> halt;
    std::function<bool(const Analysis&)> completed;
};
inline void reset(Engine& e,unsigned mb){
    e.mask=int(std::bit_floor(mb)*16384)-1;
    e.table.assign((e.mask+1)*4,{});
    e.generation=0;
    std::memset(e.route,0,sizeof(e.route));
    std::memset(e.link,0,sizeof(e.link));
    std::memset(e.snatch,0,sizeof(e.snatch));
    std::memset(e.change,0,sizeof(e.change));
    for(auto& r:e.rows){r.previous=r.plain=r.cuts[0]=r.cuts[1]=0;}
}
inline int adjust(int s,int n){
    return s>30000?s+n:s< -30000?s-n:s;
}
inline int rewardOf(const Board& b,Move m){
    int v=trade(type(b.sq[dest(m)]));
    if(up(m)){int k=type(b.sq[src(m)]);v+=piece[k+8]-piece[k];}
    return v;
}
/// 指定された損益を保てるかを、取り返す駒を順に射線から外して調べる。
inline bool holds(const Board& b,Move m,int floor){
    int square=dest(m),worth=arrival(b,m);
    int net[42],i=0;
    net[0]=rewardOf(b,m)-floor;
    if(net[0]<0)return false;
    if(worth==K||net[0]>=trade(worth)+500)return true;
    Bits occ=all(b);
    if(!drop(m))occ^=bit(src(m));
    int c=b.turn^1;
    while(worth!=K){
        Bits attackers=attacks(b,square,c,occ);
        if(!attackers)break;
        int source=low(attackers);
        if(attackers&b.kind[P])source=low(attackers&b.kind[P]);
        else while(attackers){
            int t=next(attackers);
            if(trade(type(b.sq[t]))<trade(type(b.sq[source])))source=t;
        }
        occ^=bit(source);
        int k=type(b.sq[source]);
        if(k==K&&attacks(b,square,1-c,occ))break;
        bool rise=promoteOK(k)&&((bit(source)|bit(square))&zone[c]);
        net[i+1]=trade(worth)+(rise?piece[k+8]-piece[k]:0)-net[i];
        i++;
        if(net[i]<0&&net[i-1]>0)break;
        worth=k+8*rise;
        c^=1;
    }
    while(i>0){
        net[i-1]=std::min(net[i-1],-net[i]);--i;
    }
    return net[0]>=0;
}
inline bool winsNow(const Board& b,Move m){
    auto t=moved(b,m);
    if(attacks(t,t.king[b.turn],t.turn,all(t)))return false;
    auto cc=check(t);
    if(!cc)return false;
    Batch ans;generate(t,ans,false,false,cc);
    return !ans.n;
}
/// 静止探索の入口で、有望な王手だけを全応手で検算する。
inline Move finisher(const Board& b,const Net& a){
    int c=b.turn,d=c^1,x=b.king[d];
    Bits ring=step[pc(K,c)][x],empty=full^all(b);
    if(len(ring&empty&~a.one[c])>=4)return 0;
    Bits near=ring&a.one[c]&~a.one[d];
    for(int k:{G,R,S,N,B,L})if(b.held[pc(k,c)]){
        Bits to=empty&legal[c][k]&reach(pc(k,d),x,all(b));
        Bits far=(k>=B&&!b.held[pc(P,d)]&&!b.held[pc(S,d)]&&!b.held[pc(G,d)])?~(ring|a.one[d]):0;
        if(k!=N)to&=(near|far);
        while(to){
            Move m=make(80+k,next(to));
            if(winsNow(b,m))return m;
        }
    }
    Bits contact=near&a.two[c]&~b.occupancy[c];
    while(contact){
        int t=next(contact);
        Bits from=attacks(b,t,c,all(b));
        while(from){
            int u=next(from),k=type(b.sq[u]);
            if(k==K)continue;
            bool rise=promoteOK(k)&&((bit(u)|bit(t))&zone[c]);
            if(!(step[pc(k+8*rise,c)][t]&bit(x))&&k!=R&&k!=B&&k!=L)continue;
            Move m=make(u,t,rise);
            if(winsNow(b,m))return m;
        }
    }
    return 0;
}
inline uint8_t reductions[97][640];
inline void initEngine(){
    for(int d=1;d<=96;d++)for(int i=1;i<640;i++)
        reductions[d][i]=int(.69+std::log(d)*std::log(i)*.474);
}
inline int context(int k,int t){return 81*k+t+1;}
inline void bonus(int16_t& x,int n){
    x=std::clamp<int>(x+n-x*abs(n)/15000,-15000,15000);
}
inline void trainMove(Engine& e,Stage* s,const Board& b,Move m,int points){
    bonus(e.route[b.turn][src(m)][dest(m)],points);
    int ix=context(arrival(b,m),dest(m));
    for(int delta:{1,2,4,6})if(s[-delta].previous)
        bonus(e.link[s[-delta].previous][ix],points*(delta==1?10:delta==2?7:delta==4?4:2)/10);
}
inline auto keys(const Board& b,const Stage* s){
    U j=U(81*b.king[0]+b.king[1])*0x8d7806bdec93a191ULL;
    U chain=U(s[-1].previous+1297*s[-2].previous)*0xba874acb294c1083ULL;
    return std::array<U,4>{b.form>>50,j>>50,(j^b.form)>>50,chain>>50};
}
inline bool mayCheck(const Board& b,Move m,int k,Bits& pin){
    int d=b.turn^1;
    if(reach(pc(k,d),b.king[d],0)&bit(dest(m)))return true;
    if(drop(m))return false;
    if(pin==~Bits(0))pin=shield(b,d);
    return bool(pin&bit(src(m)));
}
inline int visit(Engine& e,const Board& b,int depth,int h,int alpha,int beta,int extensions,
                 int barrier,Bits checking,bool passAllowed){
    Stage* s=e.rows+h+6;
    s->line[0]=0;
    if(e.nodes>=e.quota||((e.nodes&63)==0&&e.halt&&e.halt())){
        e.abort=true;return 0;
    }
    ++e.nodes;
    int c=b.turn;
    bool pv=beta-alpha>1,qs=depth<=0;
    if(h>0){
        int rule=repetition(e.history,barrier);
        if(rule!=2)return rule*(mate-h);
        if(declare(b))return mate-h;
        alpha=std::max(alpha,h-mate);beta=std::min(beta,mate-h-1);
        if(alpha>=beta)return alpha;
    }
    if(h==maxLine)return evaluate(b);
    Slot* start=e.table.data()+4*(b.id&e.mask);
    Slot* dst=start;
    bool found=false;
    int worst=999;
    for(int i=0;i<4;i++){
        auto& entry=start[i];
        if(entry.stamp&&entry.position==b.id){dst=&entry;found=true;break;}
        int quality=entry.stamp?entry.depth-6*((e.generation-(entry.stamp>>2))&63):-512;
        if(quality<worst){worst=quality;dst=&entry;}
    }
    int tt=found?adjust(dst->value,-h):0,flag=found?dst->stamp&3:0;
    Move first=found?dst->action:0;
    if(!pv&&found&&dst->depth>=depth&&(flag&(tt>=beta?2:1)))return tt;
    int original=alpha,best=-inf,raw=0,staticValue=0;
    bool improving=false,danger=false;
    Move refutation=0;
    auto index=keys(b,s);
    if(checking)s->plain=-inf;
    else{
        if(found)raw=dst->base;
        else{
            Net effects;
#ifdef COLD
            raw=valueOf<false,false>(b,effects,nullptr);
#else
            raw=valueOf<false,true>(b,effects,nullptr);
#endif
            if(depth==0){
                Move win=finisher(b,effects);
                if(win){s->line[0]=win;s->line[1]=0;return mate-h-1;}
            }
            raw=std::clamp(raw,-27500,27500);
        }
        int shift=0;
        for(int i=0;i<4;i++)shift+=e.change[c][i][index[i]];
        s->plain=staticValue=raw+std::clamp(shift/36,-176,176);
        improving=h>=2&&staticValue>s[-2].plain;
        if(found&&abs(tt)<29000&&(flag&(tt>staticValue?2:1)))staticValue=tt;
        if(qs){
            best=staticValue;
            if(best>=beta||depth<=-16)return best;
            alpha=std::max(alpha,best);
        }else if(!pv&&abs(beta)<29000){
            if(depth<=7&&staticValue-108*depth+46*improving>=beta)return (2*staticValue+beta)/3;
            if(passAllowed&&depth>=3&&staticValue>=beta&&len(b.occupancy[c])>2){
                auto f=b;f.turn=1-c;f.id^=1;
                int base=int(e.history.size());
                s->previous=0;e.history.emplace_back(f.id,false);
                int shortened=depth-3-depth/3-std::min(3,(staticValue-beta)/204);
                int v=-visit(e,f,shortened,h+1,-beta,1-beta,extensions,base,0,false);
                e.history.pop_back();
                if(e.abort)return 0;
                if(v>=beta)return v>30000?beta:v;
                danger=v< -30000;
                refutation=s[1].line[0];
            }
        }
    }
    if(!first&&h&&depth>=6)depth--;
    Batch& list=s->choices;
    if(!h&&!e.root.empty()){
        list.n=int(e.root.size());
        std::copy(e.root.begin(),e.root.end(),list.m);
    }else generate(b,list,qs,h!=0,checking);
    if(!list.n)return qs&&!checking?best:h-mate;
    auto l1=e.link[s[-1].previous],l2=e.link[s[-2].previous],
         l4=e.link[s[-4].previous],l6=e.link[s[-6].previous];
    auto rankOf=[&](Move m,int k){
        int i=context(k,dest(m));
        return e.route[c][src(m)][dest(m)]+l1[i]+l2[i]*3/4+l4[i]/3+l6[i]/5;
    };
    for(int i=0;i<list.n;i++){
        Move m=list.m[i];
        int to=dest(m),take=type(b.sq[to]),k=arrival(b,m);
        int& priority=s->order[i];
        if(m==first)priority=3000000;
        else if(take||up(m)){
            int gain=rewardOf(b,m);
            priority=1100000+18*gain-piece[k]+e.snatch[k][to][take];
            if(!qs&&gain<trade(k)&&!holds(b,m,-55))priority-=1350000;
        }else if(m==s->cuts[0]||m==s->cuts[1])priority=620000+(m==s->cuts[0]);
        else{
            priority=rankOf(m,k);
            if(refutation&&dest(refutation)==to)priority+=danger?18000:1600;
            if(refutation&&dest(refutation)==src(m))priority+=2400;
            if(dist[to][b.king[c^1]]<=2)priority+=drop(m)?1100:360;
        }
    }
    Bits blockers=~Bits(0);
    int searched=0,quietCount=0;
    int quota=(4+depth*depth)*(1+pv+improving)/2;
    Move champion=0;
    s[1].cuts[0]=s[1].cuts[1]=0;
    for(int i=0;i<list.n;i++){
        auto p=std::max_element(s->order+i,s->order+list.n);
        int j=int(p-s->order),priority=*p;
        Move m=list.m[j];
        list.m[j]=list.m[i];*p=s->order[i];
        int to=dest(m),k=arrival(b,m),victim=type(b.sq[to]);
        bool quiet=!up(m)&&!victim;
        int history=quiet?rankOf(m,k):0;
        if(qs&&!checking&&m!=first){
            int gain=rewardOf(b,m);
            if(best+gain+205<alpha)continue;
            if(trade(k)>gain&&!holds(b,m,-46))continue;
        }
        bool late=false,see=false;
        if(!checking&&h&&searched&&!qs&&!danger&&best> -30000){
            if(quiet){
                late=(depth<=7&&quietCount>=quota)
                    ||(!pv&&depth<=4&&staticValue+115*depth+104+history/46<alpha)
                    ||(depth<=4&&history< -3950*depth);
                see=depth<=5&&priority<600000;
            }else see=priority<0&&depth<=5;
            if((late||see)&&!mayCheck(b,m,k,blockers)){
                if(late||!holds(b,m,-(quiet?96:114)*depth))continue;
                see=false;
            }
        }
        Board child=moved(b,m);
        __builtin_prefetch(e.table.data()+4*(child.id&e.mask));
        Bits gives=check(child);
        if(!gives&&(late||(see&&!holds(b,m,-(quiet?96:114)*depth))))continue;
        int extend=0;
        if(depth>0&&extensions<7){
            if(checking&&list.n==1)extend=1;
            else if(gives&&(searched<3||depth>=4)&&holds(b,m,-78))extend=1;
        }
        int childDepth=depth-1+extend;
        int reduce=0;
        if(depth>=3&&searched>=2+pv&&!danger){
            reduce=reductions[std::min(96,depth)][searched]+1-pv-improving;
            if(checking)reduce--;
            if(gives)reduce-=2;
            if(quiet)reduce-=std::clamp(history/5250,-2,3)+(priority>=600000);
            else reduce-=(priority>0?3:1);
            reduce=std::clamp(reduce,0,childDepth-1);
        }
        s->previous=context(k,to);
        e.history.emplace_back(child.id,bool(gives));
        auto probe=[&](int limit,int high){
            return -visit(e,child,limit,h+1,-high,-alpha,extensions+extend,barrier,gives,true);
        };
        int score;
        if(searched==0)score=probe(childDepth,beta);
        else{
            score=probe(childDepth-reduce,alpha+1);
            if(!e.abort&&reduce&&score>alpha)score=probe(childDepth,alpha+1);
            if(!e.abort&&pv&&score>alpha&&score<beta)score=probe(childDepth,beta);
        }
        e.history.pop_back();
        if(e.abort)return 0;
        searched++;
        if(score>best){
            best=score;champion=m;
            if(score>alpha){
                alpha=score;
                s->line[0]=m;
                for(int n=0;n<=maxLine-h;n++){
                    s->line[n+1]=s[1].line[n];
                    if(!s->line[n+1])break;
                }
            }
        }
        if(alpha>=beta){
            if(!qs){
                int reward=std::min(1720,40*depth*depth+46*depth);
                if(!quiet)bonus(e.snatch[k][to][victim],reward);
                else{
                    if(m!=s->cuts[0]){s->cuts[1]=s->cuts[0];s->cuts[0]=m;}
                    trainMove(e,s,b,m,reward);
                    for(int x=0;x<quietCount;x++)trainMove(e,s,b,s->quiet[x],-reward*3/4);
                }
            }
            break;
        }
        if(quiet)s->quiet[quietCount++]=m;
    }
    int bound=best>=beta?2:best<=original?1:3;
    if(!qs&&!checking&&champion&&!up(champion)&&!b.sq[dest(champion)]&&abs(best)<27500){
        int error=best-s->plain;
        if(bound==3||((bound==2)==(error>0))){
            for(int j=0;j<4;j++){
                if(j==3&&h<2)continue;
                auto& delta=e.change[c][j][index[j]];
                delta=std::clamp(int(delta)-delta/28+error*std::min(depth,11)/(j==3?12:8),-3150,3150);
            }
        }
    }
    if(best&&(h||e.root.empty())&&(dst->position!=b.id||bound==3||depth+3>=dst->depth)){
        *dst={b.id,champion?champion:first,int16_t(adjust(best,h)),int16_t(raw),
              uint8_t(std::max(depth,0)),uint8_t(4*e.generation+bound)};
    }
    return best;
}
inline Analysis think(Engine& e,const Board& b,const History& past,int depth,int64_t limit,
                      const std::vector<Move>& allowed={}){
    Analysis finished{};
    e.generation=(e.generation+1)&63;
    e.history=past;
    e.history.reserve(past.size()+maxLine+2);
    e.history.push_back(mark(b));
    e.abort=false;e.quota=limit;e.nodes=0;e.root=allowed;
    Bits checking=check(b);
    Batch a;generate(b,a,false,false,checking);
    if(!a.n){finished.score=-mate;return finished;}
    finished.pv[0]=allowed.empty()?a.m[0]:allowed[0];
    for(int d=1;d<=depth;d++){
        int delta=d>=5?52:2*inf;
        for(;;){
            int low=std::max(-inf,finished.score-delta);
            int high=std::min(inf,finished.score+delta);
            int x=visit(e,b,d,0,low,high,0,0,checking,true);
            if(e.abort)return finished;
            if(x>low&&x<high){
                finished={d,x,e.rows[6].line};break;
            }
            delta*=3;
        }
        if(e.completed&&e.completed(finished))break;
        if(abs(finished.score)>30000||e.nodes>=limit)break;
    }
    return finished;
}
}
