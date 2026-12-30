#pragma once
#include "eval.hpp"
#include <atomic>
#include <chrono>
#include <functional>
using Clock=chrono::steady_clock;
long long nowMs(){return chrono::duration_cast<chrono::milliseconds>(Clock::now().time_since_epoch()).count();}
constexpr int mate=30000,none=32000;
/// 手番を含む局面と、直前の手が王手だったかを保持する。
struct Record{Key key;bool checked;};
int repeatScore(const vector<Record>& h,Key key,bool checked){
    bool us=checked,them=true;
    int found=0;
    for(int i=int(h.size())-2;i>=0;i-=2){
        them&=h[i+1].checked;
        if(h[i].key==key&&++found==3)return them?-mate:us?mate:0;
        us&=h[i].checked;
    }
    return none;
}
/// 確定値・下限・上限を区別して保存する置換表の一枠。
struct Slot{Key key;int move;int16_t value;int8_t depth,flag;};
vector<Slot> table;
int hist[2][143][143],killers[110],answer[16][143];
// 直前の駒種と到着点から、次の駒種と到着点の優先度を引く。
constexpr int stride=16*143;
int16_t response[stride][stride],correction[2][16384];
int recent[110];
int code(int t,int x){return t*143+x;}
atomic<bool> stopped{false};
atomic<long long> deadline{0};
long long nodes,limit;
int completed,best,rootMove,lastScore;
vector<Record> path;
vector<int> allowed;
function<void()> report;
void reset(int mb){
    table.assign(size_t(mb)*65536,{});
    for(auto& row:response)fill_n(row,stride,0);
    for(auto& row:correction)fill_n(row,16384,0);
    fill_n(killers,110,0);
    for(auto& side:hist)for(auto& row:side)fill_n(row,143,0);
    for(auto& row:answer)fill_n(row,143,0);
}
bool expired(){
    if(stopped||nodes>=limit)return true;
    if(!(nodes&127)&&deadline&&nowMs()>=deadline)return true;
    return false;
}
/// 優先度を指し手と一緒に並べるための一要素。
struct Choice{int move,order;};
int gain(int t){return price[t]+price[base(t)];}
// 王の周りに打てる駒だけから一手詰めを検査する。
int finishDrop(const Board& p){
    int s=p.s,k=p.king[s>0];
    if(!k)return 0;
    for(int t:{5,4,7,6,3,2})if(p.h[s<0][t]){
        for(int i=0;i<10;i++)if(reach[t][i]){
            int x=k-s*dirs[i];
            if(p.b[x]||!alive(t,relative(x,s)))continue;
            int m=t*256+x;
            if(t!=3&&!attacked(p,x,s))continue;
            Board q=play(p,m);
            if(!generate(q,false,[&](int r){return valid(play(q,r),r);}))return m;
        }
    }
    return 0;
}
// 一点の取り合いを、射線を開けながら最も安い駒から順に試算する。
int recapture(Board& p,int x,int side,int stake,int remaining){
    int cheapest=40000,origin=0,bonus=0;
    for(int i=0;i<10;i++){
        int d=dirs[i]*side,y=x-d;
        if(i<8)while(!p.b[y])y-=d;
        int t=p.b[y]*side;
        if(t<=0||t==wall||!reach[t][i]||(y!=x-d&&reach[t][i]==1))continue;
        int cost=t==8?30000:gain(t);
        if(cost<cheapest){
            origin=y;cheapest=cost;
            bonus=t<8&&t!=5&&(relative(x,side)<=3||relative(y,side)<=3)?price[t+8]-price[t]:0;
        }
    }
    if(!origin)return 0;
    if(!remaining)return stake+bonus;
    p.b[origin]=0;
    return max(0,stake+bonus-recapture(p,x,-side,cheapest+bonus,remaining-1));
}
bool losing(const Board& p,int a,int x,int t,int victim,int bonus){
    Board q=p;
    q.b[a]=0;
    return gain(victim)+bonus<recapture(q,x,-p.s,gain(t)+bonus,6);
}
// 玉に向かう直線を逆にたどり、合駒または王手駒を取れる地点を記す。
void interpose(const Board& p,bool* squares){
    int x=p.king[p.s<0];
    for(int i=0;i<10;i++){
        int d=dirs[i]*p.s,y=x+d;
        if(i<8)while(!p.b[y])y+=d;
        int v=p.b[y];
        if(v==wall||v*p.s>=0||!reach[abs(v)][i]||(y!=x+d&&reach[abs(v)][i]==1))continue;
        for(int z=x+d;z!=y+d;z+=d)squares[z]=true;
    }
}
// 固定評価だけを保存し、履歴に依存する補正は毎回加える。
Key cacheKeys[131072];
int cacheValues[131072];
int estimate(const Board& p){
    int i=p.key&131071;
    if(cacheKeys[i]!=p.key){
        cacheKeys[i]=p.key;
        cacheValues[i]=evaluate(p);
    }
    return cacheValues[i];
}
int search(const Board& p,int d,int lo,int hi,int ply,int prev,bool canPass){
    if(expired())throw 0;
    nodes++;
    bool danger=check(p),pv=hi-lo>1;
    int rep=repeatScore(path,p.key,danger);
    if(ply&&rep!=none)return rep;
    if(declare(p))return mate-ply;
    if(ply>=96||d<=-10)return evaluate(p);
    Slot& entry=table[p.key%table.size()];
    bool hit=entry.key==p.key&&entry.flag;
    int first=ply?(hit?entry.move:0):best;
    if(ply&&hit&&!pv&&entry.depth>=max(0,d)&&abs(entry.value)<28000){
        if(entry.flag==1||(entry.flag==2?entry.value>=hi:entry.value<=lo))return entry.value;
    }
    if(!hit&&d==0&&!danger&&finishDrop(p))return mate-ply-1;
    int ctx=prev?code(abs(p.b[to(prev)]),to(prev)):0;
    recent[ply]=ctx;
    int16_t& bias=correction[p.s<0][(p.king[0]*137+p.king[1]+ctx*59)&16383];
    int staticScore=danger?-none:estimate(p)+bias/16,orig=lo;
    bool quiet=d<=0&&!danger;
    if(quiet){
        if(staticScore>=hi)return staticScore;
        lo=max(lo,staticScore);
    }
    if(!pv&&!danger&&d>0&&abs(hi)<25000){
        if(d<=3&&staticScore+190*d<lo)return search(p,0,lo,hi,ply,prev,false);
        if(d<=7&&staticScore>=hi+85*d)return staticScore;
        if(canPass&&d>=3&&staticScore>=hi){
            Board q=p;q.s=-p.s;q.key=~p.key;
            path.push_back({0,false});
            int v=-search(q,d-3-d/4,-hi,1-hi,ply+1,0,false);
            path.pop_back();
            if(v>=hi&&v<28000)return v;
        }
    }
    int reply=prev?answer[abs(p.b[to(prev)])][to(prev)]:0;
    bool blocks[143]{};
    if(danger)interpose(p,blocks);
    int threats[143]{};
    int k=p.king[p.s>0];
    if(!quiet&&k){
        for(int i=0;i<10;i++){
            int step=dirs[i]*p.s,y=k;
            for(int r=1;r<=8;r++){
                y-=step;
                if(p.b[y]==wall)break;
                for(int t=1;t<16;t++)if(reach[t][i]>=r)threats[y]|=1<<t;
                if(p.b[y]||i>=8)break;
            }
        }
    }
    Choice moves[640];
    int size=0;
    generate(p,quiet,[&](int m){
        int a=from(m),x=to(m),victim=abs(p.b[x]),t=a<8?a:abs(p.b[a]);
        if(!ply&&!allowed.empty()&&find(allowed.begin(),allowed.end(),m)==allowed.end())return false;
        if(danger&&t!=8&&!blocks[x])return false;
        int next=code(t,x);
        int order=hist[p.s<0][a][x]+response[ctx][next]+(ply?response[recent[ply-1]][next]:0);
        bool direct=threats[x]&(1<<(t+(m&promote?8:0)));
        if(a>=8&&!(m&promote)&&(t==1||t==6||t==7)&&
            (relative(a,p.s)<=3||relative(x,p.s)<=3)&&m!=first&&ply)return false;
        if(m==first)order=10000000;
        else if(victim||m&promote){
            order=100000+gain(victim)*12-price[t]+(m&promote?(price[t+8]-price[t])*10:0);
            if(t!=8&&gain(victim)<gain(t)&&losing(p,a,x,t,victim,m&promote?price[t+8]-price[t]:0)){
                if(quiet)return false;
                order-=130000;
            }
        }else if(direct)order+=18000;
        else if(m==killers[ply])order+=26000;
        else if(m==reply)order+=16000;
        else if(a<8&&distanceTo(x,p.king[p.s>0])==1)order+=3000;
        moves[size++]={m,order};return size==640;
    });
    // 平凡な手の後半を選択ソートせず、王手候補と高順位手だけを先に処理する。
    int front=size;
    if(!danger&&ply&&d>0&&d<=5){
        front=partition(moves,moves+size,[](Choice c){return c.order>=14000;})-moves;
    }
    int value=quiet?staticScore:-mate+ply,chosen=0,tried=0;
    path.push_back({p.key,danger});
    for(int i=0;i<size;i++){
        int top=i;
        for(int j=i+1;j<(i<front?front:(tried<4+d*d?size:i+1));j++)if(moves[j].order>moves[top].order)top=j;
        swap(moves[i],moves[top]);
        int m=moves[i].move,x=to(m);
        bool plain=!p.b[x]&&!(m&promote);
        if(quiet&&!(m&promote)&&staticScore+gain(abs(p.b[x]))+170<lo)continue;
        if(tried&&!danger&&plain&&ply&&d<=5&&value>-27000&&
            tried>=(pv?5:2)+d*d/(pv?1:2)&&!(threats[x]&(1<<(from(m)<8?from(m):abs(p.b[from(m)]))))&&
            (from(m)<8||(k&&fileOf(k)!=fileOf(from(m))&&row(k)!=row(from(m))&&
             abs(fileOf(k)-fileOf(from(m)))!=abs(row(k)-row(from(m))))))continue;
        Board q=play(p,m);
        if(!valid(q,m))continue;
        bool forcing=check(q);
        if(tried&&!danger&&!forcing&&value>-27000&&ply){
            if(plain&&d<=6&&tried>=(pv?5:2)+d*d/(pv?1:2))continue;
            if(plain&&!pv&&d<=4&&staticScore+110*d<lo)continue;
            if(!plain&&moves[i].order<0&&d<=2&&!pv)continue;
        }
        int depth=d-1+(forcing&&d>0&&ply<6&&moves[i].order>=0);
        int v;
        if(!tried)v=-search(q,depth,-hi,-lo,ply+1,m,true);
        else{
            int reduction=0;
            if(!danger&&!forcing&&d>=2&&tried>=2)
                reduction=min(d-1,1+(tried>=6)+(tried>=15)+(d>=6)+(!pv)-(moves[i].order>6000));
            v=-search(q,depth-reduction,-lo-1,-lo,ply+1,m,true);
            if(v>lo&&reduction)v=-search(q,depth,-lo-1,-lo,ply+1,m,true);
            if(v>lo&&v<hi)v=-search(q,depth,-hi,-lo,ply+1,m,true);
        }
        tried++;
        if(v>value){value=v;chosen=m;if(!ply)rootMove=m;}
        lo=max(lo,v);
        if(lo>=hi){
            if(plain&&d>0){
                killers[ply]=m;
                if(prev)answer[abs(p.b[to(prev)])][to(prev)]=m;
                for(int j=0;j<=i;j++){
                    int w=moves[j].move;
                    if(p.b[to(w)]||w&promote)continue;
                    int& h=hist[p.s<0][from(w)][to(w)];
                    int bonus=min(1800,d*d*45);
                    int delta=j==i?bonus:-bonus/2;
                    h+=delta-h*bonus/16000;
                    int token=code(from(w)<8?from(w):abs(p.b[from(w)]),to(w));
                    for(int z=max(0,ply-1);z<=ply;z++){
                        auto& c=response[recent[z]][token];
                        c+=delta-c*bonus/12000;
                    }
                }
            }
            break;
        }
    }
    path.pop_back();
    if(!danger&&d>0&&abs(value)<20000&&(!chosen||(!p.b[to(chosen)]&&!(chosen&promote)))&&
        (value>orig||value<staticScore)&&(value<hi||value>staticScore)){
        bias=clamp(int(bias)+clamp(value-staticScore,-220,220)*min(d,8)/4,-2400,2400);
    }
    if(d>=-4&&(!hit||entry.depth<=d+2)&&abs(value)<28000)
        entry={p.key,chosen,int16_t(value),int8_t(max(0,d)),int8_t(value>=hi?2:value<=orig?3:1)};
    return value;
}
int solve(const Board& p,const vector<Record>& h,int depth,long long budget){
    auto moves=legal(p);
    nodes=completed=lastScore=0;limit=budget;path=h;
    if(moves.empty())return 0;
    best=allowed.empty()?moves.front():allowed.front();
    for(auto& row:hist[p.s<0])for(int& v:row)v/=2;
    try{
        for(int d=1;d<=depth;d++){
            int window=d>=5?65:none;
            rootMove=best;
            int v=search(p,d,max(-none,lastScore-window),min(none,lastScore+window),0,0,false);
            if(abs(v-lastScore)>=window)v=search(p,d,-none,none,0,0,false);
            best=rootMove;lastScore=v;completed=d;
            if(report)report();
            if(abs(v)>28000||stopped||(deadline&&nowMs()>=deadline))break;
        }
    }catch(int){}
    return best;
}
