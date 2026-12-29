#pragma once
#include "engine.hpp"
namespace sa {
constexpr int large=10000000;
/// 連続した子の範囲、打ち手と証明数。手順の根は0番。
struct Branch{
    int proof=1,disproof=1,first=-1,total=0;
    Move action=0;
};
/// 詰将棋で使用する木は通常探索の置換表とは共有しない。
struct MateTree{
    std::vector<Branch> items;
    std::function<bool()> stop;
    U seen[66]{};
    int nodes=0,bound=0;
    size_t capacity=1100000;
    bool truncated=false,abort=false;
};
inline void solveLeaf(Branch& node,bool success){
    node.proof=success?0:large;
    node.disproof=success?large:0;
}
inline int cost(const Branch& n,bool attack){return attack?n.proof:n.disproof;}
inline void develop(MateTree& tree,int at,const Board& b,int h,int phi,int delta){
    if(tree.abort)return;
    if(((tree.nodes++&15)==0&&tree.stop())||tree.items.size()+640>tree.capacity){
        tree.abort=true;return;
    }
    bool attack=!(h&1);
    tree.seen[h]=b.id;
    if(tree.items[at].first<0){
        for(int j=h-2;j>=0;j-=2)if(tree.seen[j]==b.id){
            solveLeaf(tree.items[at],false);return;
        }
        int start=int(tree.items.size());
        tree.items[at].first=start;
        Batch candidates;generate(b,candidates);
        if(!attack&&!candidates.n){solveLeaf(tree.items[at],true);return;}
        if(h==tree.bound){
            tree.truncated=true;solveLeaf(tree.items[at],false);return;
        }
        Bits exposed=~Bits(0);
        for(int j=0;j<candidates.n;j++){
            Move m=candidates.m[j];
            if(attack&&(!mayCheck(b,m,arrival(b,m),exposed)||!check(moved(b,m))))continue;
            Branch child;
            child.action=m;
            tree.items.push_back(child);
        }
        int n=int(tree.items.size())-start;
        tree.items[at].total=n;
        if(!n){solveLeaf(tree.items[at],false);return;}
    }
    const int start=tree.items[at].first,end=start+tree.items[at].total;
    while(!tree.abort){
        int lowest=large,second=large,chosen=start,sum=0;
        for(int i=start;i<end;i++){
            int val=cost(tree.items[i],attack);
            sum=std::min(large,sum+cost(tree.items[i],!attack));
            if(val<lowest){second=lowest;lowest=val;chosen=i;}
            else if(val<second)second=val;
        }
        int p=attack?lowest:sum,d=attack?sum:lowest;
        tree.items[at].proof=p;tree.items[at].disproof=d;
        if(!p||!d||p>=phi||d>=delta)return;
        int limit=std::min(large,second+1);
        int childPhi=attack?std::min(phi,limit):phi-p+tree.items[chosen].proof;
        int childDelta=attack?delta-d+tree.items[chosen].disproof:std::min(delta,limit);
        auto t=moved(b,tree.items[chosen].action);
        develop(tree,chosen,t,h+1,childPhi,childDelta);
    }
}
inline std::vector<Move> traceProof(const MateTree& tree,int at,bool attack){
    const auto& root=tree.items[at];
    std::vector<Move> route;
    for(int i=root.first;i<root.first+root.total;i++){
        if(tree.items[i].proof)continue;
        auto child=traceProof(tree,i,!attack);
        if(child.size()+1>route.size()){
            route.clear();route.push_back(tree.items[i].action);
            route.insert(route.end(),child.begin(),child.end());
        }
        if(attack)break;
    }
    return route;
}
/// 1=全応手を証明、0=不詰が確定、-1=時間や探索上限による打ち切り。
inline int prove(MateTree& tree,const Board& b,int depth,std::vector<Move>& route){
    tree.items.reserve(1024);
    for(int d:{1,3,5,7,9,13,21,35,63}){
        if(d>depth)break;
        tree.items.clear();tree.items.emplace_back();
        tree.bound=d;tree.truncated=false;
        develop(tree,0,b,0,large,large);
        if(tree.abort)return -1;
        if(tree.items[0].proof==0){
            route=traceProof(tree,0,true);return 1;
        }
        if(!tree.truncated&&tree.items[0].disproof==0)return 0;
    }
    return -1;
}
}
