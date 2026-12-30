#pragma once
#include "tree.hpp"

namespace tk {
/// 攻方手番では子の証明数の最小値、受方手番では和を持つ。
struct Branch{
    int yes=1,no=1;
    int start=-1,length=0;
    Move via=0;
    bool unknown=false;
};
/// 連続王手だけの有限木。未展開、循環、深さ上限を区別する。
class Solver{
    static constexpr int cap=10000000;
    vector<Branch> tree;
    U ancestors[100]{};
    function<bool()> stop;
    bool cancelled=false;
    void expand(const Board& b,int i,int ply,int left){
        ++nodes;
        auto& parent=tree[i];
        for(int j=ply-2;j>=0;j-=2)if(ancestors[j]==b.hash){
            parent.yes=cap;parent.no=0;return;
        }
        bool offense=ply%2==0;
        Moves a;generate(b,a);
        if(!a.n||left==0){
            bool mateNow=!offense&&!a.n;
            parent.unknown=a.n>0;
            parent.yes=mateNow?0:cap;parent.no=mateNow?cap:0;
            return;
        }
        int start=tree.size();
        parent.start=start;
        for(int k=0;k<a.n;k++){
            Move m=a.m[k];
            if(offense&&!checks(play(b,m)))continue;
            Branch child;
            child.via=m;tree.push_back(child);
        }
        tree[i].length=int(tree.size())-start;
        if(!tree[i].length){tree[i].yes=cap;tree[i].no=0;}
    }
    void prove(const Board& b,int i,int p,int left,int goal,int limit){
        if((nodes%32==0&&stop())||tree.size()>850000){cancelled=true;return;}
        if(tree[i].start<0)expand(b,i,p,left);
        ancestors[p]=b.hash;
        bool attack=p%2==0;
        for(;;){
            auto& branch=tree[i];
            if(!branch.no||!branch.yes)return;
            int sum=0,low=cap,second=cap,choice=-1;
            bool uncertain=false;
            for(int j=branch.start;j<branch.start+branch.length;j++){
                auto& ch=tree[j];
                int cost=attack?ch.yes:ch.no;
                sum=min(cap,sum+(attack?ch.no:ch.yes));
                if(cost<low){second=low;low=cost;choice=j;}
                else second=min(second,cost);
                if(attack||!ch.no)uncertain|=ch.unknown;
            }
            branch.yes=attack?low:sum;
            branch.no=attack?sum:low;
            branch.unknown=uncertain;
            if(!branch.yes||!branch.no||branch.yes>=goal||branch.no>=limit||choice<0)return;
            int nextA=attack?min(goal,second+1):goal-sum+tree[choice].yes;
            int nextB=attack?limit-sum+tree[choice].no:min(limit,second+1);
            Board child=play(b,tree[choice].via);
            prove(child,choice,p+1,left-1,nextA,nextB);
            if(cancelled)return;
        }
    }
    vector<Move> extract(int i,int ply)const{
        auto& branch=tree[i];vector<Move> line;
        for(int j=branch.start;j<branch.start+branch.length;j++)if(!tree[j].yes){
            auto sub=extract(j,ply+1);
            if(line.empty()||(ply%2?sub.size()+1>line.size():sub.size()+1<line.size())){
                line=std::move(sub);line.insert(line.begin(),tree[j].via);
            }
        }
        return line;
    }
public:
    uint64_t nodes=0;
    bool refuted=false;
    /// 全応手が詰む場合にのみ手順を返し、上限による打ち切りを不詰に含めない。
    vector<Move> solve(const Board& b,int maximum,function<bool()> out){
        nodes=0;refuted=cancelled=false;stop=std::move(out);
        tree.reserve(2048);
        for(int depth:{1,3,5,7,9,13,19,29,45,63,81}){
            if(depth>maximum||stop())break;
            tree.clear();tree.emplace_back();
            prove(b,0,0,depth,cap,cap);
            if(cancelled)break;
            if(!tree[0].yes)return extract(0,0);
            if(!tree[0].no&&!tree[0].unknown){refuted=true;break;}
        }
        return {};
    }
};
}
