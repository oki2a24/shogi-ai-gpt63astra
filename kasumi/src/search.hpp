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
atomic<bool> stopped{false};
atomic<long long> deadline{0};
long long nodes,limit;
int completed,best,rootMove,lastScore;
vector<Record> path;
vector<int> allowed;
function<void()> report;
void reset(int mb){
    table.assign(size_t(mb)*65536,{});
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
    int staticScore=danger?-none:evaluate(p),orig=lo;
    bool quiet=d<=0&&!danger;
    if(quiet){
        if(staticScore>=hi)return staticScore;
        lo=max(lo,staticScore);
    }
    if(!pv&&!danger&&d>0&&abs(hi)<25000){
        if(d<=5&&staticScore>=hi+115*d)return staticScore;
        if(canPass&&d>=3&&staticScore>=hi){
            Board q=p;q.s=-p.s;q.key=~p.key;
            path.push_back({0,false});
            int v=-search(q,d-3-d/4,-hi,1-hi,ply+1,0,false);
            path.pop_back();
            if(v>=hi&&v<28000)return v;
        }
    }
    int reply=prev?answer[abs(p.b[to(prev)])][to(prev)]:0;
    Choice moves[640];
    int size=0;
    generate(p,quiet,[&](int m){
        int a=from(m),x=to(m),victim=abs(p.b[x]),t=a<8?a:abs(p.b[a]);
        if(!ply&&!allowed.empty()&&find(allowed.begin(),allowed.end(),m)==allowed.end())return false;
        int order=hist[p.s<0][a][x];
        if(m==first)order=10000000;
        else if(victim||m&promote){
            order=100000+gain(victim)*12-price[t]+(m&promote?(price[t+8]-price[t])*10:0);
            if(!(m&promote)&&gain(victim)<gain(t)&&attacked(p,x,-p.s))order-=105000;
        }else if(m==killers[ply])order+=26000;
        else if(m==reply)order+=16000;
        else if(a<8&&distanceTo(x,p.king[p.s>0])==1)order+=3000;
        moves[size++]={m,order};return size==640;
    });
    int value=quiet?staticScore:-mate+ply,chosen=0,tried=0;
    path.push_back({p.key,danger});
    for(int i=0;i<size;i++){
        int top=i;
        for(int j=i+1;j<size;j++)if(moves[j].order>moves[top].order)top=j;
        swap(moves[i],moves[top]);
        int m=moves[i].move,x=to(m);
        bool plain=!p.b[x]&&!(m&promote);
        if(quiet&&!(m&promote)&&staticScore+gain(abs(p.b[x]))+170<lo)continue;
        Board q=play(p,m);
        if(!valid(q,m))continue;
        bool forcing=check(q);
        if(tried&&!pv&&!danger&&!forcing&&plain&&d<=3&&value>-27000&&
            (tried>=4+d*d*2||staticScore+140*d<lo))continue;
        int depth=d-1+(forcing&&d>0&&ply<12&&moves[i].order>=0);
        int v;
        if(!tried)v=-search(q,depth,-hi,-lo,ply+1,m,true);
        else{
            int reduction=0;
            if(!danger&&!forcing&&plain&&d>=2&&tried>=3)
                reduction=min(d-1,1+(tried>=8)+(d>=6)+(!pv)-(moves[i].order>6000));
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
                    h+=(j==i?bonus:-bonus/2)-h*bonus/16000;
                }
            }
            break;
        }
    }
    path.pop_back();
    if(d>=0&&(!hit||entry.depth<=d+2)&&abs(value)<28000)
        entry={p.key,chosen,int16_t(value),int8_t(d),int8_t(value>=hi?2:value<=orig?3:1)};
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
