#include "search.h"
#include "evaluate.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
namespace hayate {
namespace {
constexpr int Max=128,Infinity=32000;
enum Bound {Upper=1,Lower=2,Exact=3};
/// 詰みの距離をこの局面からの手数として持つ。
struct Entry {
    uint64_t key;
    Move move;
    int16_t value,eval;
    uint8_t depth,gen;
    /// 根から数えた詰み得点に変換する。
    int score(int n) const {return value>=Terminal?value-n:value<=-Terminal?value+n:value;}
};
/// 同じ添字の候補を一度に確認できるよう、置換表を4個ずつまとめる。
struct alignas(64) Bucket {Entry slot[4];};
static_assert(sizeof(Bucket)==64);

/// 局面ごとに再利用する領域。応手の調査は必ず次の段で行う。
struct Frame {
    Position p;
    Set checks;
    Moves moves;
    int order[768],eval,len;
    Move line[Max],killer[2]{},last;
    bool path;
    /// 優先度に添字を埋め込み、最大値探索の分岐をなくす。
    Move pick(int i){
        int top=order[i];
        for(int j=i+1;j<moves.n;j++)top=std::max(top,order[j]);
        int j=1023-(top&1023);
        order[j]=order[i]+i-j;
        order[i]=top>>10;
        std::swap(moves.data[i],moves.data[j]);
        return moves.data[i];
    }
};

constexpr int gain(const Position& p,Move m){
    int t=p.mover(m);
    return swing(type(p.cell[to(m)]))+(up(m)?BoardValue[t+8]-BoardValue[t]:0);
}
// 交換を続けるかは各手番で選べる。ピンと途中の成りは無視し、枝刈りの目安にのみ使う。
bool enough(const Position& p,Move m,int target){
    int diff=gain(p,m)-target;
    if(diff<0)return false;
    int t=p.mover(m)+8*up(m);
    diff=swing(t)-diff;
    if(diff<=0)return true;
    Set occ=p.occ();
    if(!drop(m))occ^=one(from(m));
    int c=p.turn;
    for(;;){
        c^=1;
        Set reach=attackers(p,to(m),c,occ);
        if(!reach)break;
        int a=take(reach),cost=swing(type(p.cell[a]));
        while(reach && cost>swing(P)){
            int sq=take(reach),worth=swing(type(p.cell[sq]));
            if(worth<cost){cost=worth;a=sq;}
        }
        occ^=one(a);
        if(cost==swing(K)&&attackers(p,to(m),c^1,occ))break;
        diff=cost-diff;
        if(diff<(c==p.turn?1:0)){c^=1;break;}
    }
    return c!=p.turn;
}
void adjust(int16_t& x,int d){x+=d-x*std::abs(d)/16384;}
int historyKey(const Position& p,Move m){return (p.mover(m)+8*up(m))*81+to(m);}
constexpr int Kinds=16*81;
}

/// 各深さの局面、手の履歴と置換表を所有する。
struct Search::Data {
    std::vector<Bucket> table;
    int generation=0;
    Frame f[Max+2];
    int16_t history[2][88][81]{},follow[Kinds][Kinds]{};
    Move reply[Kinds]{};
    int reductions[Max][768]{};
    std::vector<Event> trail;
    // 上位12ビットが一度も出ていなければ、実戦の棋譜を遡る必要はない。
    bool historical[4096];
    int root=0,sel=0;
    uint64_t nodes=0;
    bool halt=false;
    const std::atomic<bool>* stop=nullptr;
    const Budget* b=nullptr;

    /// 持ち時間を消費する初期化は対局開始より前に済ませる。
    Data(int mb):table(size_t(std::max(1,mb))*16384){
        for(int d=1;d<Max;d++)
            for(int i=1;i<768;i++)
                reductions[d][i]=int(.55+std::log(d)*std::log(i)/2.17);
    }
    /// 一致する項目を探し、なければ古く浅い項目を上書き候補として返す。
    Entry* locate(uint64_t key,bool& hit){
        Bucket& bucket=table[uint64_t(Set(key)*table.size()>>64)];
        int low=10000;
        Entry* replace=&bucket.slot[0];
        for(Entry& e:bucket.slot){
            if(e.key==key&&e.gen){
                e.gen=generation|(e.gen&3);
                hit=true;
                return &e;
            }
            int quality=!e.gen?-999:e.depth-((generation-(e.gen&252))&255)*2;
            if(quality<low){replace=&e;low=quality;}
        }
        hit=false;
        return replace;
    }
    /// 得点の上下限と距離を記録する。深い探索の結果を優先する。
    void store(Entry* e,uint64_t key,int d,int n,int v,int ev,Move m,int bound){
        if(e->key==key){
            if(!m)m=e->move;
            if(bound!=Exact && d+4<e->depth)return;
        }
        *e={key,m,int16_t(v+(v>=Terminal?n:v<=-Terminal?-n:0)),int16_t(ev),
            uint8_t(d),uint8_t(generation|bound)};
    }
    /// 停止信号、節点数、時計を検査する。
    bool ended(){
        return halt=stop->load(std::memory_order_relaxed)||(b->nodes && nodes>=b->nodes)||
            (!(nodes&31)&&Time::now()>=b->hard);
    }
    /// 仮想パスより前の履歴は反復の根拠にしない。
    int cycle(int n,int start){
        int idx=root+n;
        if(!historical[trail[idx].id>>52])start=std::max(start,root);
        int seen=1;
        for(int i=idx-4;i>=start;i-=2){
            if(trail[i].id!=trail[idx].id||++seen<4)continue;
            bool us=true,them=true;
            for(int j=i;j<idx;j+=2){
                us&=trail[j+1].check;
                them&=trail[j+2].check;
            }
            f[n].path=true;
            return us?n-Win:them?Win-n:0;
        }
        return Infinity;
    }
    /// 応手履歴の参照に使う直前の着手の添字を返す。
    int previous(int n){
        return f[n].last?historyKey(f[n-1].p,f[n].last):0;
    }
    /// 置換表の手、得な駒取り、過去に有効だった応手を優先する。
    void order(Frame& a,Move tt,int prev,bool quiet){
        auto& p=a.p;
        for(int i=0;i<a.moves.n;i++){
            Move m=a.moves.data[i];
            int s;
            if(m==tt)s=1000000;
            else if(p.cell[to(m)]||up(m)){
                s=16*gain(p,m)-BoardValue[p.mover(m)]+(to(a.last)==to(m)&&a.last?2400:0);
                s+=quiet||enough(p,m,-48)?150000:-65000;
            }else if(m==a.killer[0])s=100000;
            else if(m==a.killer[1])s=95000;
            else if(m==reply[prev])s=90000;
            else s=history[p.turn][from(m)][to(m)]+follow[prev][historyKey(p,m)]-(drop(m)?48:0);
            a.order[i]=s*1024+1023-i;
        }
    }
    /// 枝刈りに成功した静かな手を強化し、それより前に調べた手を減点する。
    void train(Frame& a,int d,int prev,int index){
        auto& p=a.p;
        Move best=a.moves.data[index];
        if(best!=a.killer[0]){a.killer[1]=a.killer[0];a.killer[0]=best;}
        if(prev)reply[prev]=best;
        int bonus=std::min(1850,48*d*d+48*d);
        for(int i=0;i<=index;i++){
            Move m=a.moves.data[i];
            if(p.cell[to(m)]||up(m))continue;
            int delta=m==best?bonus:-bonus/2;
            adjust(history[p.turn][from(m)][to(m)],delta);
            if(prev)adjust(follow[prev][historyKey(p,m)],delta);
        }
    }
    /// 主変化探索を行い、指定深さからは静止探索に移る。
    int solve(int n,int depth,int alpha,int beta,int start,bool canPass);
};

int Search::Data::solve(int n,int depth,int alpha,int beta,int start,bool canPass){
    Frame& a=f[n];
    a.len=0;
    a.path=false;
    if(ended())return 0;
    nodes++;
    sel=std::max(sel,n);
    auto& p=a.p;
    bool check=bool(a.checks),pv=beta-alpha>1,qs=depth<=0;
    trail[root+n]={p.id,check};
    if(n){
        int repeat=cycle(n,start);
        if(repeat!=Infinity)return repeat;
        if(declareWin(p))return Win-n;
        if(n>=Max-1)return evaluate(p);
        alpha=std::max(alpha,n-Win);
        beta=std::min(beta,Win-1-n);
        if(alpha>=beta)return alpha;
    }
    bool hit;
    Entry* entry=locate(p.id,hit);
    Move tt=hit?entry->move:0;
    int bound=hit?entry->gen&3:0;
    int cached=hit?entry->score(n):0;
    if(!pv&&hit&&entry->depth>=depth&&(bound&(cached>=beta?Lower:Upper)))return cached;
    int original=alpha,best=n-Win;
    int raw=a.eval=hit?entry->eval:check?0:evaluate(p);
    int est=!check&&(bound&(cached>raw?Lower:Upper))?cached:raw;
    Frame& child=f[n+1];
    if(qs&&!check){
        best=est;
        if(best>=beta){
            if(!hit)store(entry,p.id,0,n,best,raw,0,Lower);
            return best;
        }
        if(depth<=-14)return best;
        alpha=std::max(alpha,best);
        // 主変化の末尾でも、成りや駒取りに限らず即詰みを確認する。
        if(pv&&depth>=-1){
            generateKnown(p,a.moves,Checks,a.checks);
            for(Move m:a.moves){
                child.p=p;
                play(child.p,m);
                generate(child.p,child.moves);
                if(!child.moves.n){
                    a.line[0]=m;
                    a.len=1;
                    return Win-1-n;
                }
            }
        }
    }
    bool better=n>=2&&!check&&a.eval>f[n-2].eval;
    bool danger=false;
    if(!qs&&!pv&&!check&&std::abs(beta)<Terminal){
        if(depth<=6&&est>=beta+132*depth-(better?55:0))return (est+beta)/2;
        if(canPass&&depth>=3&&est>=beta&&raw>=beta-100&&
           (p.side[p.turn]&~(p.units[K]|p.units[P]|p.units[L]))){
            child.p=p;
            child.p.turn^=1;
            child.p.id^=1;
            child.checks=0;
            child.last=0;
            int reduce=3+depth/4+std::min(3,(est-beta)/250);
            int pass=-solve(n+1,depth-reduce,-beta,-beta+1,root+n+1,false);
            if(halt)return 0;
            if(pass>=beta)return pass>=Terminal?beta:pass;
            danger=pass<=-Terminal;
        }
    }
    if(!qs&&n&&depth>=5&&!tt&&!check)--depth;
    generateKnown(p,a.moves,qs?Tactics:All,a.checks);
    if(!a.moves.n)return (!qs||check)?n-Win:best;
    if(n==0&&!b->choices.empty()){
        auto& allow=b->choices;
        auto end=std::remove_if(a.moves.data,a.moves.data+a.moves.n,[&](Move m){
            return std::find(allow.begin(),allow.end(),m)==allow.end();
        });
        a.moves.n=int(end-a.moves.data);
    }
    int prev=previous(n);
    order(a,tt,prev,qs);
    int done=0,quiets=0;
    Move bestMove=0;
    bool skip=false;
    Set checks[8]{};
    int their=p.king[1-p.turn];
    if(!qs&&!check&&their!=None){
        for(int t=P;t<=R;t++)if(p.hand[p.turn][t])checks[t]=attack(man(t,1-p.turn),their,p.occ());
    }
    for(int i=0;i<a.moves.n;i++){
        Move m=a.pick(i);
        int dest=to(m),order=a.order[i];
        bool quiet=!p.cell[dest]&&!up(m);
        bool prune=n&&best>-Terminal&&!check&&!danger;
        if(qs&&prune){
            if(est+gain(p,m)+185<=alpha&&!up(m))continue;
            if(!enough(p,m,-65))continue;
        }
        if(!qs&&prune&&quiet&&skip&&drop(m)&&!(checks[p.mover(m)]&one(dest)))continue;
        child.p=p;
        play(child.p,m);
        child.last=m;
        child.checks=checkers(child.p);
        bool gives=bool(child.checks);
        if(!qs&&prune&&!gives){
            if(quiet){
                ++quiets;
                if(!pv&&depth<=6&&quiets>(3+depth*depth)*(better?2:1))skip=true;
                if(skip)continue;
                if(depth<=3&&order<8000&&est+115+depth*154<=alpha)continue;
                if(depth<=5&&order<14000&&!enough(p,m,-80*depth))continue;
            }else if(depth<=4&&order<0&&!enough(p,m,-95*depth))continue;
        }
        int ext=0;
        if(!qs&&n<Max/2){
            if(check&&a.moves.n==1)ext=1;
            else if(gives&&depth>=2&&(pv||enough(p,m,0)))ext=1;
            else if(pv&&n&&a.last&&dest==to(a.last)&&p.cell[dest]&&depth<=3&&depth>=2)ext=1;
        }
        int next=depth-1+ext,v;
        if(!done)v=-solve(n+1,next,-beta,-alpha,start,true);
        else{
            int r=0;
            if(next>=1&&done>=2+int(pv)&&!gives&&!check&&!danger){
                r=reductions[depth][done]-int(pv)-int(better);
                if(!quiet)r-=order>=0?2:1;
                else r-=std::clamp(order/4500,-2,2);
                r=std::clamp(r,0,next-1);
            }
            v=-solve(n+1,next-r,-alpha-1,-alpha,start,true);
            if(!halt&&v>alpha&&r)v=-solve(n+1,next,-alpha-1,-alpha,start,true);
            if(!halt&&pv&&v>alpha&&v<beta)v=-solve(n+1,next,-beta,-alpha,start,true);
        }
        if(halt)return 0;
        ++done;
        a.path|=child.path;
        if(v>best||(!n&&!bestMove)){
            best=v;
            bestMove=m;
            if(v>alpha){
                alpha=v;
                if(pv){
                    a.line[0]=m;
                    std::copy_n(child.line,child.len,a.line+1);
                    a.len=1+child.len;
                }
                if(alpha>=beta){
                    if(quiet&&!qs)train(a,depth,prev,i);
                    break;
                }
            }
        }
    }
    if(!a.path&&(n||b->choices.empty()))
        store(entry,p.id,std::max(0,depth),n,best,raw,bestMove,best>=beta?Lower:best>original?Exact:Upper);
    return best;
}

Search::Search(int mb):data(std::make_unique<Data>(mb)){}
Search::~Search()=default;
void Search::reset(){
    auto& a=*data;
    std::fill(a.table.begin(),a.table.end(),Bucket{});
    std::memset(a.history,0,sizeof a.history);
    std::memset(a.follow,0,sizeof a.follow);
    std::memset(a.reply,0,sizeof a.reply);
    for(auto& x:a.f)x.killer[0]=x.killer[1]=0;
}

Result Search::think(const Position& p,std::span<const Event> past,const Budget& budget,
                     const std::atomic<bool>& stop,Report report){
    Data& a=*data;
    a.generation=(a.generation+4)&252;
    a.b=&budget;
    a.stop=&stop;
    a.nodes=a.sel=0;
    a.halt=false;
    a.trail.assign(past.begin(),past.end());
    if(!past.empty()&&past.back().id==p.id)a.trail.pop_back();
    a.root=int(a.trail.size());
    std::memset(a.historical,0,sizeof a.historical);
    for(auto e:a.trail)a.historical[e.id>>52]=true;
    a.trail.resize(a.root+Max+2);
    auto& node=a.f[0];
    node.p=p;
    node.checks=checkers(p);
    node.last=0;
    generate(p,node.moves);
    Result r;
    for(Move m:node.moves){
        auto& c=budget.choices;
        if(c.empty()||std::find(c.begin(),c.end(),m)!=c.end()){
            r.pv={m};
            break;
        }
    }
    if(r.pv.empty()){r.score=-Win;return r;}
    for(int d=1;d<=std::clamp(budget.depth,1,96);d++){
        int delta=d>=5?40:Infinity*2;
        int low=std::max(-Infinity,r.score-delta),high=std::min(Infinity,r.score+delta);
        int score;
        for(;;){
            score=a.solve(0,d,low,high,0,false);
            if(a.halt)break;
            if(score<=low)low=std::max(-Infinity,score-delta);
            else if(score>=high)high=std::min(Infinity,score+delta);
            else break;
            delta*=2;
            if(delta>8000){low=-Infinity;high=Infinity;}
        }
        if(a.halt||!node.len)break;
        r={score,d,a.sel,a.nodes,{node.line,node.line+node.len}};
        if(report)report(r);
        if(std::abs(score)>=Terminal||Time::now()>=budget.soft||a.ended())break;
    }
    r.nodes=a.nodes;
    return r;
}
}
