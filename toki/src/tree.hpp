#pragma once
#include "value.h"
#include <functional>
#include <memory>
#include <cmath>

namespace tk {
constexpr int infinity=32000,mate=31000,maxPly=108,span=16*81;
/// 手番を含む局面と、その手番が王手を受けていたかを記録する。
struct Trace{U key;bool attacked;};
using Trail=vector<Trace>;
inline Trace stamp(const Board& b){return {b.hash,checks(b)!=0};}
inline int repetition(const Trail& history,const Board& b,int floor=0){
    int n=history.size(),same=0;
    for(int i=n-4;i>=floor;i-=2)if(history[i].key==b.hash&&++same==3){
        bool us=true,them=true;
        for(int j=i;j<n;j+=2){
            us&=history[j+1].attacked;them&=history[j].attacked;
        }
        return us?-1:them?1:0;
    }
    return 2;
}
/// 置換表1枠。手番からの得点と未補正評価を保持する。
struct Entry{
    U hash;Move move;int16_t score,base;uint8_t depth,flag;
};
/// 一つの反復で完了した主変化。
struct Result{Move line[maxPly]{};int depth=0,score=0;};
/// 通常探索で共有する表、局面履歴、停止条件、主変化。
struct Search{
    vector<Entry> table;
    vector<int16_t> follow;
    int16_t quiet[2][90][81],correct[4][2][16384],capture[16][81][16];
    Move killer[maxPly][2];
    int key[maxPly+8],val[maxPly],age=0;
    Move pv[maxPly][maxPly];
    Trail trail;
    vector<Move> restrictTo;
    uint64_t nodes=0,limit=0;
    bool abort=false;
    function<bool()> expired;
    function<bool(const Result&)> notify;
};
inline int reduceBy[100][641];
inline void initSearch(){
    for(int d=1;d<100;d++)for(int n=1;n<=640;n++)
        reduceBy[d][n]=int(.65+log(d)*log(n)/1.94);
}
inline void reset(Search& s,int mb){
    s.table.assign(bit_floor(size_t(mb)*65536),{});
    s.follow.assign((span+1)*span,0);
    memset(s.quiet,0,sizeof s.quiet);memset(s.correct,0,sizeof s.correct);
    memset(s.capture,0,sizeof s.capture);memset(s.killer,0,sizeof s.killer);
    s.age=0;
}
inline Entry* cluster(Search& s,U h){return &s.table[h&(s.table.size()-4)];}
inline int encode(int v,int p){return v>30000?v+p:v< -30000?v-p:v;}
inline void remember(Search& s,U h,int ply,int depth,int v,int bound,int base,Move m){
    Entry* line=cluster(s,h),*target=line;int minRank=10000;
    for(int i=0;i<4;i++){
        Entry* pt=line+i;
        if(pt->hash==h){
            if(!m)m=pt->move;
            if(bound!=3&&pt->depth>depth+3)return;
            target=pt;break;
        }
        int rank=pt->depth+2*((pt->flag&3)==3)-2*((s.age-(pt->flag>>2))&63);
        if(rank<minRank){minRank=rank;target=pt;}
    }
    *target={h,m,int16_t(encode(v,ply)),int16_t(base),uint8_t(depth),uint8_t(s.age*4+bound)};
}
inline int gain(int k){return points[k]+pocket[raw(k)];}
inline int profit(const Board& b,Move m){
    return gain(kind(b.a[to(m)]))+(pro(m)?points[kind(arrival(b,m))]-points[kind(b.a[src(m)])]:0);
}
// 交換を続けるかを取り返し側が選べるものとして下限を調べる。
inline bool exchange(const Board& b,Move m,int threshold){
    int t=to(m),u=kind(arrival(b,m));
    int val=profit(b,m)-threshold;
    if(val<0)return false;
    val-=gain(u);
    if(val>=0)return true;
    Bits o=occupied(b)&~bit(t);
    if(!drop(m))o^=bit(src(m));
    int c=1-b.us;
    while(Bits a=attackers(b,t,c,o)){
        Bits least=a&b.pawns;
        if(!least)least=a&b.lances;
        if(!least)least=a&b.knights;
        if(!least)least=a&b.silvers;
        if(!least)least=a&b.golds;
        if(!least)least=a&b.bishops;
        if(!least)least=a&b.rooks;
        if(!least)least=a;
        int i=first(least),k=kind(b.a[i]);
        o^=bit(i);
        if(k==K&&attackers(b,t,c^1,o))break;
        bool promote=k<K&&k!=G&&((bit(i)|bit(t))&zone[c]);
        val=-val-1-gain(k+8*promote)+(promote?points[k+8]-points[k]:0);
        c^=1;
        if(val>=0)break;
    }
    return c!=b.us;
}
inline int label(const Board& b,Move m){return kind(arrival(b,m))*81+to(m);}
inline void bump(int16_t& h,int v){
    v=clamp(v,-2100,2100);
    h+=v-int(h)*abs(v)/12288;
}
inline int history(Search& s,const Board& b,int ply,Move m,int v=0){
    auto& q=s.quiet[b.us][src(m)][to(m)];
    int score=q*2,slot=label(b,m);
    if(v)bump(q,v);
    for(int k:{1,2,4,6}){
        int prev=s.key[ply+8-k];
        if(!prev)continue;
        auto& h=s.follow[prev*span+slot];
        score+=k<=2?h:h/2;
        if(v)bump(h,k<=2?v:v/2);
    }
    return score;
}
inline int adjust(Search& s,const Board& b,int ply,int delta=0,int scale=0){
    U kings=b.king[0]*81+b.king[1];
    U last=s.key[ply+7]*1567+s.key[ply+6];
    U idx[]={b.shape,kings,b.shape^(kings*393241),last^(last>>13)};
    int total=0;
    for(int i=0;i<4;i++){
        auto& h=s.correct[i][b.us][idx[i]&16383];
        total+=h;
        if(scale)h=clamp(int(h)+(clamp(delta,-300,300)*64-int(h))*min(16,scale+1)/128,-9600,9600);
    }
    return clamp(total/170,-185,185);
}
inline bool mateOne(const Board& b,Move& found){
    int c=b.us,t=b.king[c^1];Bits o=occupied(b),zone1=step[K][t];
    auto tryMove=[&](Move m){
        Board q=play(b,m);
        if(attackers(q,b.king[c],c^1,occupied(q)))return false;
        Moves a;generate(q,a,false,false,true);
        if(a.n)return false;
        found=m;return true;
    };
    for(int k=R;k>=L;k--)if(b.hand[c][k]){
        Bits targets=cover(man(1-c,k),t,o)&~o&~dead[man(c,k)];
        if(k!=N)targets&=zone1;
        while(targets){
            int j=pop(targets);
            if(k!=N&&!attackers(b,j,c,o))continue;
            if(tryMove(put(k,j)))return true;
        }
    }
    Bits movers=b.army[c]&~bit(b.king[c]);
    movers&=wide[t]|b.bishops|b.rooks|b.lances;
    while(movers){
        int i=pop(movers),u=b.a[i],k=kind(u);
        Bits dst=cover(u,i,o)&zone1&~b.army[c];
        while(dst){
            int j=pop(dst);
            if(!attackers(b,j,c,o^bit(i)))continue;
            if(k<K&&k!=G&&((bit(i)|bit(j))&zone[c])&&
                (cover(man(c^1,k+8),t,o)&bit(j))&&tryMove(act(i,j,1)))return true;
            if(!(dead[u]&bit(j))&&(cover(man(c^1,k),t,o)&bit(j))&&tryMove(act(i,j)))return true;
        }
    }
    return false;
}
inline int visit(Search& s,const Board& b,int d,int alpha,int beta,int p,int floor,int extensions,bool pass){
    s.pv[p][0]=0;
    if(s.nodes>=s.limit||(!(s.nodes&63)&&s.expired&&s.expired())){
        s.abort=true;return 0;
    }
    ++s.nodes;
    if(p>=maxPly-2)return 0;
    int c=b.us,e=1-c;
    bool root=p==0,pv=beta>alpha+1,q=d<=0;
    if(!root){
        if(s.trail.size()>=12){
            int outcome=repetition(s.trail,b,floor);
            if(outcome!=2)return outcome*(mate-p);
        }
        alpha=max(alpha,p-mate);beta=min(beta,mate-p-1);
        if(alpha>=beta)return alpha;
        if((zone[c]&bit(b.king[c]))&&win(b))return mate-p;
    }
    bool check=checks(b);
    Entry* group=cluster(s,b.hash);
    Entry* hit=nullptr;
    for(int i=0;i<4;i++)if(group[i].hash==b.hash&&group[i].flag){hit=group+i;break;}
    Move tt=hit?hit->move:0;
    int ttScore=hit?encode(hit->score,-p):0;
    if(hit&&!pv&&!root&&hit->depth>=d&&
       (hit->flag&(ttScore>=beta?2:1)))return ttScore;
    int old=alpha,best=p-mate;
    int rawValue=check?0:hit?hit->base:clamp(evaluate(b),-25000,25000);
    int eval=rawValue+(check?0:adjust(s,b,p));
    s.val[p]=check?-infinity:eval;
    bool improving=!check&&p>=2&&eval>s.val[p-2];
    if(!check&&q){
        if(d==0&&!hit&&(pv||eval<beta)){
            Move m;
            if(mateOne(b,m)){
                s.pv[p][0]=m;s.pv[p][1]=0;return mate-p-1;
            }
        }
        best=eval;
        if(best>=beta)return best;
        alpha=max(alpha,best);
        if(d< -10)return best;
    }
    bool threat=false;
    if(!check&&!pv&&!root&&!q&&abs(beta)<29000){
        if(d<=7&&eval-81*d+improving*38>=beta)return (eval+beta)/2;
        if(pass&&eval>=beta&&d>=3&&eval>=beta+32*d-120){
            Board other=b;flip(other);
            s.key[p+8]=0;
            s.trail.push_back({b.hash,false});
            int r=3+d/3+min(3,(eval-beta)/182);
            int v=-visit(s,other,d-r,-beta,1-beta,p+1,s.trail.size(),extensions,false);
            s.trail.pop_back();
            if(s.abort)return 0;
            if(v>=beta)return v>30000?beta:v;
            threat=v< -30000;
        }
    }
    if(!tt&&!root&&d>=4&&!check)d--;
    Moves moves;generate(b,moves,q,!root);
    if(!moves.n)return best;
    int order[640];
    int end=0;
    int quietMax=(2+d*d)*(improving?2:1);
    bool thin=!check&&!root&&!threat&&d<=6&&!q;
    Bits open=shields(b,b.king[e],e)&b.army[c];
    Bits o=occupied(b);
    for(int j=0;j<moves.n;j++){
        Move m=moves.m[j];int t=to(m);
        if(m==tt)order[j]=2000000;
        else if(tactical(b,m)){
            int k=kind(arrival(b,m));
            int h=s.capture[k][t][kind(b.a[t])];
            order[j]=(q||exchange(b,m,-80)?700000:-90000)+profit(b,m)*16-points[k]+h;
        }else if(m==s.killer[p][0])order[j]=500000;
        else if(m==s.killer[p][1])order[j]=450000;
        else order[j]=history(s,b,p,m);
        if(thin&&order[j]<4500&&!tactical(b,m)){
            bool checkMove=(open&&!drop(m)&&(open&bit(src(m))))||
                (cover(man(e,kind(arrival(b,m))),b.king[e],o)&bit(t));
            if(checkMove)order[j]+=70000;
        }
        end++;
    }
    int done=0,quietCount=0;
    Move chosen=0,failed[64];int nfail=0;
    s.trail.push_back({b.hash,check});
    for(int i=0;i<end;i++){
        if(thin&&quietCount>=quietMax&&best> -29000){
            for(int j=i;j<end;){
                if(order[j]<4500&&!tactical(b,moves.m[j])){
                    --end;order[j]=order[end];moves.m[j]=moves.m[end];
                }else j++;
            }
            if(i==end)break;
            thin=false;
        }
        int top=i;
        for(int j=i+1;j<end;j++)if(order[j]>order[top])top=j;
        swap(order[top],order[i]);swap(moves.m[top],moves.m[i]);
        Move m=moves.m[i];
        if(root&&!s.restrictTo.empty()&&find(s.restrictTo.begin(),s.restrictTo.end(),m)==s.restrictTo.end())continue;
        int k=kind(arrival(b,m)),t=to(m);
        bool quiet=!tactical(b,m);
        int h=quiet?history(s,b,p,m):s.capture[k][t][kind(b.a[t])];
        bool mayCheck=(open&&!drop(m)&&(open&bit(src(m))))||
            (cover(man(e,k),b.king[e],o)&bit(t));
        if(!root&&!check&&!threat&&best> -29000&&!mayCheck){
            if(q){
                if((done>3&&!pv&&to(m)!=s.key[p+7]%81)||eval+profit(b,m)+135<alpha||!exchange(b,m,-36))continue;
            }else if(done){
                if(quiet){
                    if(d<=6&&quietCount>=quietMax&&h<4500)continue;
                    if(d<=5&&eval+112*d+60+h/80<alpha)continue;
                    if(d<=5&&h< -5400*d)continue;
                    if(d<=6&&!exchange(b,m,-92*d))continue;
                }else if(d<=5&&order[i]<0&&!exchange(b,m,-96*d))continue;
            }
        }
        Board child=play(b,m);
        __builtin_prefetch(cluster(s,child.hash));
        bool gives=mayCheck&&checks(child);
        int ext=!q&&extensions<5&&((gives&&(done<3||d>=4)&&exchange(b,m,-155))||(check&&moves.n==1));
        int nd=d-1+ext;
        s.key[p+8]=label(b,m);
        int v;
        if(!done)v=-visit(s,child,nd,-beta,-alpha,p+1,floor,extensions+ext,true);
        else{
            int r=0;
            if(d>=3&&done>=1+int(pv)){
                r=reduceBy[min(99,d)][done+1]-pv;
                r+=!pv; if(improving&&r>1)r--;
                r-=int(check)+int(gives)+int(threat);
                r-=quiet?h/6400:1+h/5500;
                if(quiet&&order[i]>400000)r--;
                if(!quiet&&order[i]<0)r+=2;
                r=clamp(r,0,max(0,nd-1));
            }
            v=-visit(s,child,nd-r,-alpha-1,-alpha,p+1,floor,extensions+ext,true);
            if(!s.abort&&r&&v>alpha)v=-visit(s,child,nd,-alpha-1,-alpha,p+1,floor,extensions+ext,true);
            if(!s.abort&&pv&&v>alpha&&v<beta)v=-visit(s,child,nd,-beta,-alpha,p+1,floor,extensions+ext,true);
        }
        if(s.abort)break;
        done++;quietCount+=quiet;
        if(v>best){
            best=v;chosen=m;
            if(v>alpha){
                alpha=v;
                if(pv){
                    s.pv[p][0]=m;
                    int j=0;
                    do{s.pv[p][j+1]=s.pv[p+1][j];}while(s.pv[p+1][j++]&&j<maxPly-2);
                }
                if(alpha>=beta){
                    if(!q){
                        int bonus=min(1900,32*d*d+84*d);
                        if(quiet){
                            if(s.killer[p][0]!=m){s.killer[p][1]=s.killer[p][0];s.killer[p][0]=m;}
                            history(s,b,p,m,bonus);
                        }else bump(s.capture[k][t][kind(b.a[t])],bonus);
                        for(int j=0;j<nfail;j++){
                            Move f=failed[j];
                            if(!tactical(b,f)){if(quiet)history(s,b,p,f,-bonus*3/4);}
                            else bump(s.capture[kind(arrival(b,f))][to(f)][kind(b.a[to(f)])],-bonus/2);
                        }
                    }
                    break;
                }
            }
        }
        if(nfail<64)failed[nfail++]=m;
    }
    s.trail.pop_back();
    if(s.abort)return 0;
    int bound=best>=beta?2:best<=old?1:3;
    if(!q&&!check&&abs(best)<29000&&chosen&&!tactical(b,chosen)&&
        (bound==3||(bound==2?best>eval:best<eval)))adjust(s,b,p,best-eval,d);
    if(!root||s.restrictTo.empty())remember(s,b.hash,p,max(0,d),best,bound,rawValue,chosen);
    return best;
}
inline Result decide(Search& s,const Board& b,const Trail& past,int depth,uint64_t budget,const vector<Move>& only={}){
    s.age=(s.age+1)&63;s.nodes=0;s.limit=budget;s.abort=false;
    s.trail=past;s.trail.reserve(past.size()+maxPly);s.restrictTo=only;
    fill_n(s.key,8,0);
    Moves moves;generate(b,moves);
    Result answer;
    if(!moves.n||win(b))return answer;
    answer.line[0]=only.empty()?moves.m[0]:only[0];
    for(int d=1;d<=depth;d++){
        int delta=d<5?infinity:48;
        int lo=max(-infinity,answer.score-delta),hi=min(infinity,answer.score+delta);
        for(;;){
            int v=visit(s,b,d,lo,hi,0,0,0,true);
            if(s.abort)return answer;
            delta=min(infinity,delta*3);
            if(v<=lo){lo=max(-infinity,v-delta);continue;}
            if(v>=hi){hi=min(infinity,v+delta);continue;}
            if(s.pv[0][0])copy_n(s.pv[0],maxPly,answer.line);
            answer.depth=d;answer.score=v;break;
        }
        if((s.notify&&s.notify(answer))||abs(answer.score)>30000)break;
    }
    return answer;
}
}
