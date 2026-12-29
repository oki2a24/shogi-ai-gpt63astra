#pragma once
#include "rating.hpp"
#include <cmath>
#include <memory>
#include <functional>
#include <limits>
namespace mio {
constexpr int mate=30000,inf=31000,stopDepth=110;
/// 手番込みの履歴。check は直前の手が王手なら真。
struct Visit{U key;bool check;};
using Path=std::vector<Visit>;
/// 2は継続。1と-1は現手番から見た勝敗。仮想パス境界は越えない。
inline int repeat(const Path& h,int start=0){
    int end=int(h.size())-1,n=0;
    for(int i=end-4;i>=start;i-=2)if(h[i].key==h[end].key&&++n==3){
        bool us=true,them=true;
        for(int j=end;j>i;j-=2){us&=h[j-1].check;them&=h[j].check;}
        return us?-1:them?1:0;
    }
    return 2;
}
/// 探索値の上下界を含む16バイトの記録。
struct Record{
    U key;
    Move move;
    int16_t score,eval;
    uint8_t depth,meta;
};
static_assert(sizeof(Record)==16);
/// 完了した読みの手順と深さ。
struct Result{
    int score=0,depth=0;
    std::array<Move,stopDepth+2> pv{};
};
/// 各深さで繰り返し利用する作業領域。
struct Frame{
    Moves moves;
    int order[640],eval,previous;
    Move killer[2],selected[640];
    int quiets;
    std::array<Move,stopDepth+2> pv;
};
/// スレッド固有の探索状態。評価定数以外を局間で共有しない。
struct Engine{
    std::vector<Record> hash;
    size_t mask;
    uint8_t age;
    Frame stack[stopDepth+3];
    int16_t quiet[2][89][81],capture[16][81][16],follow[1297][1297],adjust[3][2][16384];
    Path path;
    std::vector<Move> restrict;
    long long nodes,limit;
    bool abort;
    std::function<bool()> done;
    std::function<bool(const Result&)> report;
};
inline void reset(Engine& e,int mb){
    e.mask=(size_t(1)<<std::bit_width(unsigned(mb)))*8192-1;
    e.hash.assign((e.mask+1)*4,{});
    e.age=0;
    for(auto& a:e.stack){a.killer[0]=a.killer[1]=0;a.previous=0;a.eval=0;}
    std::fill_n(&e.quiet[0][0][0],sizeof(e.quiet)/2,0);
    std::fill_n(&e.capture[0][0][0],sizeof(e.capture)/2,0);
    std::fill_n(&e.follow[0][0],sizeof(e.follow)/2,0);
    std::fill_n(&e.adjust[0][0][0],sizeof(e.adjust)/2,0);
}
inline int index(const Pos& p,Move m){return 1+81*kind(p,m)+dst(m);}
inline int exchange(const Pos& p,Move m){
    int s=dst(m),k=kind(p,m),c=p.turn^1;
    int gain[42]={swing(p.cell[s]&15)+(up(m)?worth[k]-worth[k-8]:0)};
    Bits o=occ(p);
    if(!drop(m))o^=bit(src(m));
    int n=0;
    while(k!=K){
        Bits a=threats(p,c,s,o);
        if(!a)break;
        int i=0,cheap=50000;
        while(a){
            int j=pop(a),v=swing(p.cell[j]&15);
            if(v<cheap){i=j;cheap=v;}
        }
        int v=p.cell[i]&15;
        bool pro=v<=R&&v!=G&&((bit(i)|bit(s))&zone[c]);
        gain[n+1]=swing(k)+(pro?worth[v+8]-worth[v]:0)-gain[n];
        ++n;
        if(std::max(-gain[n-1],gain[n])<0)break;
        k=v+8*pro;c^=1;o^=bit(i);
    }
    while(n>0){gain[n-1]=std::min(gain[n-1],-gain[n]);--n;}
    return gain[0];
}
inline int encode(int v,int d){return v>29000?v+d:v< -29000?v-d:v;}
inline void learn(int16_t& slot,int bonus){
    slot+=bonus-int(slot)*abs(bonus)/16384;
}
inline void history(Engine& e,const Pos& p,Frame* a,Move m,int bonus){
    int i=index(p,m);
    learn(e.quiet[p.turn][src(m)][dst(m)],bonus);
    if(a[-1].previous)learn(e.follow[a[-1].previous][i],bonus);
    if(a[-2].previous)learn(e.follow[a[-2].previous][i],bonus/2);
}
/// 利きで絞っても詰みの結論は必ず全回避の生成で確認する。
inline Move finish(const Pos& p,const Control& a){
    int c=p.turn,j=p.king[1-c];
    Bits near=step[K][j], vacant=full&~occ(p);
    if(num(near&vacant&~a.one[c])>2)return 0;
    for(int k:{G,R,S,B,N,L})if(p.hand[c][k]){
        Bits v=vacant&attack((1-c)*16+k,j,occ(p))&allow[c][k];
        v&=(a.safe[c]|(k==N?~near:Bits(0)));
        while(v){
            Move m=make(81+k,pop(v));
            Moves l;generate(next(p,m),l);
            if(!l.n)return m;
        }
    }
    Bits dest=near&a.two[c]&~a.one[1-c]&~p.own[c];
    while(dest){
        int s=pop(dest); Bits b=threats(p,c,s,occ(p));
        while(b){
            int i=pop(b),k=p.cell[i]&15;
            bool pro=k<=R&&k!=G&&((bit(s)|bit(i))&zone[c]);
            if(k==K||!(attack(c*16+k+8*pro,s,occ(p)^bit(i))&bit(j)))continue;
            Move m=make(i,s,pro);
            Pos q=next(p,m);
            if(threats(q,1-c,q.king[c],occ(q)))continue;
            Moves l;generate(q,l);if(!l.n)return m;
        }
    }
    return 0;
}
inline int reduction[96][640];
inline void reductions(){
    for(int d=1;d<96;d++)for(int i=1;i<640;i++)
        reduction[d][i]=int(0.65+std::log(d)*std::log(i)/2.28);
}
inline int lookup(const Pos& p,int k){
    U mixed=U(81*p.king[0]+p.king[1])*U(0x9e3779b97f4a7c15ULL);
    return int((k==0?p.pawns:k==1?mixed:p.pawns^mixed)>>50);
}
inline int search(Engine& e,const Pos& p,int ply,int depth,int alpha,int beta,
                  int ext,int boundary,bool pass){
    Frame* a=&e.stack[ply+2];
    a->pv[0]=0;
    if(e.nodes>=e.limit||(!(e.nodes&63)&&e.done&&e.done())){
        e.abort=true;return 0;
    }
    ++e.nodes;
    const bool q=depth<=0,pv=beta>alpha+1,root=!ply;
    const int c=p.turn;
    bool check=e.path.back().check;
    if(!root){
        int rep=repeat(e.path,boundary);
        if(rep!=2)return rep*(mate-ply);
        if(declaration(p))return mate-ply;
        alpha=std::max(alpha,-mate+ply);beta=std::min(beta,mate-ply-1);
        if(alpha>=beta)return alpha;
    }
    if(ply>=stopDepth-2)return rate(p);
    int orig=alpha,best=-inf;
    Record* group=&e.hash[(p.key&e.mask)*4],*slot=group;
    int weakest=1000;
    bool hit=false;
    for(int i=0;i<4;i++){
        Record* r=group+i;
        if(r->key==p.key&&r->meta){hit=true;slot=r;break;}
        int merit=r->depth-4*int((e.age-(r->meta>>2))&63);
        if(merit<weakest){weakest=merit;slot=r;}
    }
    int tt=hit?encode(slot->score,-ply):0,flag=hit?slot->meta&3:0;
    Move hashMove=hit?slot->move:0;
    if(!pv&&hit&&slot->depth>=depth&&((tt>=beta?2:1)&flag))return tt;
    int rawVal=0,eval=0;
    bool improving=false,danger=false;
    Move threat=0;
    if(!check){
        int correction=0;
        for(int k=0;k<3;k++)correction+=e.adjust[k][c][lookup(p,k)];
        if(!hit){
            Control control;
            rawVal=evaluate<false>(p,nullptr,control);
            if(depth==0&&!root){
                if(Move m=finish(p,control)){a->pv[0]=m;a->pv[1]=0;return mate-ply-1;}
            }
        }else rawVal=slot->eval;
        rawVal=std::clamp(rawVal,-25000,25000);
        a->eval=eval=rawVal+std::clamp(correction/32,-210,210);
        improving=ply>=2&&eval>a[-2].eval;
        if(hit&&abs(tt)<28000&&((tt>eval?2:1)&flag))eval=tt;
        if(q){
            best=eval;
            if(best>=beta)return best;
            alpha=std::max(alpha,best);
            if(depth<=-13)return best;
        }else if(!pv&&abs(beta)<28000){
            if(depth<=7&&eval-(100*depth-45*improving)>=beta)return (eval+beta)/2;
            if(pass&&depth>=3&&eval>=beta&&a[-1].previous&&num(p.own[c])>2){
                Pos null=p;null.turn^=1;null.key^=1;
                a->previous=0;
                int start=int(e.path.size());
                e.path.push_back({null.key,false});
                int rd=3+depth/3+std::min(3,(eval-beta)/210);
                int v=-search(e,null,ply+1,depth-rd,-beta,-beta+1,ext,start,false);
                e.path.pop_back();
                if(e.abort)return 0;
                if(v>=beta)return v>29000?beta:v;
                danger=v< -29000;
                threat=a[1].pv[0];
            }
        }
    }else a->eval=-inf;
    if(!hashMove&&depth>=6&&!root)--depth;
    auto& list=a->moves;list.n=0;
    generate(p,list,q,!root,check?checks(p):0);
    if(!list.n)return q&&!check?best:-mate+ply;
    if(root&&!e.restrict.empty()){
        int n=0;
        for(int i=0;i<list.n;i++){
            Move m=list.a[i];
            if(std::find(e.restrict.begin(),e.restrict.end(),m)!=e.restrict.end())list.a[n++]=m;
        }
        list.n=n;
    }
    auto prev=e.follow[a[-1].previous],older=e.follow[a[-2].previous];
    for(int i=0;i<list.n;i++){
        Move m=list.a[i];
        int j=dst(m),v=p.cell[j]&15,k=kind(p,m);
        int score=0;
        if(m==hashMove)score=10000000;
        else if(v||up(m)){
            score=800000+12*swing(v)-worth[k]+(up(m)?6*(worth[k]-worth[k-8]):0)
                  +e.capture[k][j][v];
            if(!q&&swing(k)>swing(v)&&exchange(p,m)<-50)score-=900000;
        }else if(m==a->killer[0]||m==a->killer[1])score=700000-(m!=a->killer[0]);
        else{
            int x=index(p,m);
            score=e.quiet[c][src(m)][j]+prev[x]+older[x]/2;
            if(threat){
                if(j==dst(threat))score+=danger?18000:1800;
                if(src(m)==dst(threat))score+=1200;
            }
            if(drop(m)&&dist[j][p.king[1-c]]<=2)score+=600;
        }
        a->order[i]=score;
    }
    a[1].killer[0]=a[1].killer[1]=0;
    a->quiets=0;
    int tried=0;
    Move choice=0;
    for(int n=0;n<list.n;n++){
        int ix=int(std::max_element(a->order+n,a->order+list.n)-a->order);
        Move m=list.a[ix];int order=a->order[ix];
        list.a[ix]=list.a[n];a->order[ix]=a->order[n];
        int s=dst(m),v=p.cell[s]&15,k=kind(p,m);
        bool quiet=!v&&!up(m);
        if(q&&!check&&m!=hashMove){
            int delta=swing(v)+(up(m)?worth[k]-worth[k-8]:0);
            if(best+delta+190<alpha)continue;
            if(swing(k)>delta&&exchange(p,m)<-65)continue;
        }
        Pos child=next(p,m);
        bool gives=checks(child);
        int h=quiet?e.quiet[c][src(m)][s]+prev[index(p,m)]+older[index(p,m)]/2:0;
        if(!root&&!q&&!danger&&tried&&best> -28000&&!check){
            if(quiet&&!gives){
                if(depth<=7&&a->quiets>=(3+depth*depth)*(1+improving+pv)/2+1)continue;
                if(depth<=4&&!pv&&eval+105*depth+100+h/50<alpha)continue;
                if(depth<=5&&h< -3300*depth)continue;
                if(depth<=5&&order<700000&&exchange(p,m)<-92*depth)continue;
            }else if(!gives&&depth<=5&&order<0&&exchange(p,m)<-95*depth)continue;
        }
        int extend=!q&&ext<8&&((check&&list.n==1)||
            (gives&&(tried<3||depth>=4)&&exchange(p,m)>=-50));
        int d=depth-1+extend,red=0;
        if(depth>=3&&tried>=2+pv&&!danger){
            red=reduction[std::min(depth,95)][tried]+(!pv)+(!improving)-1;
            if(check)red--;
            if(gives)red-=2;
            if(quiet)red-=std::clamp(h/5300,-2,3)+(order>=700000);
            else red-=order>=0?3:1;
            red=std::clamp(red,0,d-1);
        }
        ++tried;
        a->previous=index(p,m);
        e.path.push_back({child.key,gives});
        auto descend=[&](int dep,int top){
            return -search(e,child,ply+1,dep,-top,-alpha,ext+extend,boundary,true);
        };
        int value;
        if(tried==1)value=descend(d,beta);
        else{
            value=descend(d-red,alpha+1);
            if(red&&value>alpha&&!e.abort)value=descend(d,alpha+1);
            if(pv&&value>alpha&&value<beta&&!e.abort)value=descend(d,beta);
        }
        e.path.pop_back();
        if(e.abort)return 0;
        if(value>best){
            best=value;choice=m;
            if(value>alpha){
                alpha=value;a->pv[0]=m;
                for(int j=0;j<stopDepth-ply;j++)
                    if(!(a->pv[j+1]=a[1].pv[j]))break;
                if(alpha>=beta){
                    if(!q){
                        int bonus=std::min(1700,32*depth*depth+60*depth);
                        if(quiet){
                            if(m!=a->killer[0]){a->killer[1]=a->killer[0];a->killer[0]=m;}
                            history(e,p,a,m,bonus);
                            for(int i=0;i<a->quiets;i++)history(e,p,a,a->selected[i],-bonus*2/3);
                        }else learn(e.capture[k][s][v],bonus);
                    }
                    break;
                }
            }
        }
        if(quiet)a->selected[a->quiets++]=m;
    }
    int type=best>=beta?2:best<=orig?1:3;
    if(!check&&!q&&abs(best)<26000&&choice&&!up(choice)&&!p.cell[dst(choice)]
        &&(type==3||(type==2?best>a->eval:best<a->eval))){
        for(int k=0;k<3;k++){
            auto& x=e.adjust[k][c][lookup(p,k)];
            x=std::clamp(x+(best-a->eval)*std::min(depth,12)/9-x/32,-3600,3600);
        }
    }
    if(best&&(!root||e.restrict.empty())&&(slot->key!=p.key||type==3||slot->depth<=depth+3)){
        *slot={p.key,choice?choice:hashMove,int16_t(encode(best,ply)),int16_t(rawVal),
            uint8_t(std::max(depth,0)),uint8_t((e.age<<2)|type)};
    }
    return best;
}
/// ルートの制限候補は合法手に限る。反復を完了できない場合にも初期手を返す。
inline Result think(Engine& e,const Pos& p,const Path& before,int depth,long long nodes,
                    const std::vector<Move>& subset={}){
    e.nodes=0;e.limit=nodes;e.abort=false;
    e.age=(e.age+1)&63;e.restrict=subset;
    e.path=before;e.path.reserve(before.size()+128);e.path.push_back({p.key,bool(checks(p))});
    e.stack[0].previous=e.stack[1].previous=0;
    Moves l;generate(p,l);
    Result r;
    if(!l.n){r.score=-mate;return r;}
    r.pv[0]=subset.empty()?l.a[0]:subset[0];
    for(int d=1;d<=depth;d++){
        int width=d>=5?58:inf*2,val;
        do{
            int lo=std::max(-inf,r.score-width),hi=std::min(inf,r.score+width);
            val=search(e,p,0,d,lo,hi,0,0,true);
            if(e.abort)return r;
            if(val>lo&&val<hi)break;
            width*=3;
        }while(true);
        r.score=val;r.depth=d;r.pv=e.stack[2].pv;
        if(e.report&&e.report(r))break;
        if(abs(val)>29000||e.nodes>=nodes)break;
    }
    return r;
}
}
