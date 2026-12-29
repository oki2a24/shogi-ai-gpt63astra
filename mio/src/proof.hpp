#pragma once
#include "board.hpp"
#include <functional>
#include <vector>
namespace mio {
/// 1は詰み、-1は不詰、0は未解決。
struct Answer{int status=0,visits=0;std::vector<Move> pv;};
/// 節点は手番側から見た証明数と反証数を保持する。子は連続領域。
struct Branch{
    int proof=1,refute=1,begin=0,end=0;
    Move m=0;
    uint16_t length=0;
};
/// この木は詰み探索ごとに破棄し、異なる経路の証明を混ぜない。
struct Proof{
    std::vector<Branch> pool;
    std::function<bool()> done;
    int count=0,maxSize,depth;
    bool halt=false,limited=false;
    U keys[81];
};
constexpr int huge=100000000;
inline void dfpn(Proof& a,const Pos& p,int ix,int ply,int x,int y){
    if(a.done()){a.halt=true;return;}
    Branch& b=a.pool[ix];
    if(!b.begin){
        a.count++;
        if(ply>a.depth){a.limited=true;b.proof=ply%2?0:huge;b.refute=huge-b.proof;return;}
        for(int i=ply-4;i>=0;i-=2)if(a.keys[i]==p.key){
            b.proof=ply%2?0:huge;b.refute=huge-b.proof;return;
        }
        Moves moves;generate(p,moves);
        if(int(a.pool.size())+moves.n>a.maxSize){a.halt=true;return;}
        b.begin=int(a.pool.size());
        Bits discover=blockers(p,1-p.turn);
        int j=p.king[1-p.turn];
        for(int i=0;i<moves.n;i++){
            Move m=moves.a[i];
            if(!(ply&1)){
                int k=kind(p,m),s=dst(m);
                if((drop(m)||!(discover&bit(src(m))))&&!(attack(p.turn*16+k,s,occ(p))&bit(j))){
                    if(k!=L&&k!=B&&k!=R&&k!=H&&k!=D)continue;
                    if(!(attack(p.turn*16+k,s,0)&bit(j)))continue;
                }
                if(!checks(next(p,m)))continue;
            }
            a.pool.push_back({1,1,0,0,m,0});
        }
        b.end=int(a.pool.size());
    }
    a.keys[ply]=p.key;
    for(;;){
        b.proof=huge;b.refute=0;
        int second=huge,best=-1;
        for(int i=b.begin;i<b.end;i++){
            auto& v=a.pool[i];
            if(v.refute<b.proof){second=b.proof;b.proof=v.refute;best=i;}
            else second=std::min(second,v.refute);
            b.refute=std::min(huge,b.refute+v.proof);
        }
        if(!b.proof||!b.refute){
            b.length=b.proof?0:100;
            for(int i=b.begin;i<b.end;i++){
                auto& v=a.pool[i];
                if(!b.proof&&!v.refute)b.length=std::min<int>(b.length,v.length+1);
                if(!b.refute)b.length=std::max<int>(b.length,v.length+1);
            }
            return;
        }
        if(b.proof>=x||b.refute>=y||best<0)return;
        auto& v=a.pool[best];
        dfpn(a,next(p,v.m),best,ply+1,std::min(huge,y-b.refute+v.proof),std::min(x,second+1));
        if(a.halt)return;
    }
}
inline Answer attempt(const Pos& p,const std::function<bool()>& done,int capacity,int depth){
    Proof a{};
    a.done=done;a.maxSize=capacity;a.depth=depth;
    a.pool.reserve(capacity);a.pool.emplace_back();
    dfpn(a,p,0,0,huge,huge);
    Answer r;r.visits=a.count;
    if(a.halt)return r;
    int ix=0;
    if(!a.pool[0].proof){
        r.status=1;
        for(;;){
            auto& b=a.pool[ix];
            if(!b.length)break;
            int chosen=-1;
            for(int i=b.begin;i<b.end;i++){
                auto& v=a.pool[i];
                if(v.length+1==b.length&&(b.proof?!v.proof:!v.refute)){chosen=i;break;}
            }
            if(chosen<0)return {};
            ix=chosen;r.pv.push_back(a.pool[ix].m);
        }
    }else if(!a.pool[0].refute&&!a.limited)r.status=-1;
    return r;
}

/// 時間内に短い証明が得られなければ、直前に確認済みの詰みを使う。
inline Answer solve(const Pos& p,const std::function<bool()>& done,int capacity=1000000){
    Answer r=attempt(p,done,capacity,75);
    while(r.pv.size()>=3&&!done()){
        auto q=attempt(p,done,std::min(capacity,125000),int(r.pv.size())-2);
        r.visits+=q.visits;
        if(q.status!=1)break;
        r.pv.swap(q.pv);
    }
    return r;
}
}
