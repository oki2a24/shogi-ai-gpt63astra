#pragma once
#include "read.h"
namespace hibiki {
/// 王手が尽きた場合と、手数・時間で打ち切った場合を分ける。
enum class Proof {yes,no,shortage,timeout};
using Route=std::vector<Action>;
/// 打ち切り検査と循環検出に必要な、詰み専用の探索状態。
struct Problem{
    std::function<bool()> stop;
    int64_t nodes=0;
    Key stack[65]{};
};
inline Proof force(Problem& p,const State& s,int ply,int left,Route& path){
    if((p.nodes++&15)==0&&p.stop())return Proof::timeout;
    for(int i=ply-2;i>=0;i-=2)if(p.stack[i]==s.hash)return Proof::no;
    p.stack[ply]=s.hash;
    List all;
    list(s,all);
    bool attack=ply%2==0;
    if(!attack&&!all.size)return Proof::yes;
    if(!left)return Proof::shortage;
    int king=s.king[s.side^1];
    Map hide=attack?screens(s,s.side^1):0;
    Map busy=occupied(s);
    bool unknown=false;
    for(int i=0;i<all.size;i++){
        Action m=all.items[i];
        if(attack){
            Map from=placed(m)?0:square(origin(m));
            if(!(hide&from)&&!(reach(16*s.side+pieceAfter(s,m),goal(m),busy&~from)&square(king)))continue;
        }
        State child=play(s,m);
        if(attack&&!checkers(child))continue;
        Route line;
        auto verdict=force(p,child,ply+1,left-1,line);
        if(verdict==Proof::timeout)return verdict;
        if(verdict==Proof::shortage){unknown=true;continue;}
        if(verdict==Proof::no){
            if(!attack)return verdict;
            continue;
        }
        if(attack||line.size()+1>path.size()){
            path.clear();path.push_back(m);
            path.insert(path.end(),line.begin(),line.end());
        }
        if(attack)return Proof::yes;
    }
    if(unknown)return Proof::shortage;
    return attack?Proof::no:Proof::yes;
}
/// 全応手を詰ませた最初の手数で、最長の防御手順を返す。
inline Proof solve(Problem& p,const State& s,int maxDepth,Route& route){
    for(int d=1;d<=maxDepth;d+=2){
        route.clear();
        auto r=force(p,s,0,d,route);
        if(r!=Proof::shortage)return r;
    }
    return Proof::timeout;
}
}
