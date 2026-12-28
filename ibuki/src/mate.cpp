#include "mate.hpp"
#include <limits>
namespace ibuki {
namespace {
constexpr int Infinity=100000000;
/// 各節点は手番側の目標に対する証明数と反証数を持つ。
struct Node{
    int proof=1,disproof=1,head=-1;
    uint16_t size=0;
    Move m=0;
    /// 現在の手番側にとって勝ちか負けかを記録する。
    void finish(bool win){
        proof=win?0:Infinity;
        disproof=win?Infinity:0;
    }
};

/// 経路ごとに異なる節点を割り当て、循環時の結論を別の経路へ移さない。
struct Tree{
    std::vector<Node> nodes;
    U64 trail[65];
    const std::function<bool()>& stop;
    int limit,cap,visits=0;
    bool aborted=false,bounded=false;
    /// 深さとメモリと外部時計を別々に制限する。
    Tree(const std::function<bool()>& fn,int budget):stop(fn),cap(budget){
        nodes.reserve(std::min(budget,1500000));
    }
    /// 攻方は合法な王手、玉方は合駒・移動・捕獲をすべて列挙する。
    void expand(Node& n,const Board& b,int ply){
        if((!(visits++&31)&&stop&&stop())||cap<=0){aborted=true;return;}
        bool attack=ply%2==0;
        for(int i=ply-2;i>=0;i-=2) if(trail[i]==b.key){
            bounded=true;
            n.finish(!attack);
            return;
        }
        Moves list;
        generate(b,list);
        n.head=int(nodes.size());
        for(auto m:list){
            if(attack&&!checkers(play(b,m))) continue;
            if(ply>=limit){bounded=true;n.finish(!attack);return;}
            if(nodes.size()>=nodes.capacity()||--cap<=0){aborted=true;return;}
            nodes.emplace_back().m=m;
            ++n.size;
        }
        if(!n.size) n.finish(false);
    }
    /// 目標が確定するか、次点の方が有力になるまで最小反証数の枝を掘る。
    void prove(Node& n,const Board& b,int ply,int a,int d){
        if(n.head<0) expand(n,b,ply);
        trail[ply]=b.key;
        while(!aborted&&n.size&&n.proof&&n.disproof){
            int best=Infinity,second=Infinity,total=0,choice=n.head;
            for(int j=n.head;j<n.head+n.size;j++){
                Node& child=nodes[j];
                total=std::min(Infinity,total+child.proof);
                if(child.disproof<best){
                    second=best;best=child.disproof;choice=j;
                }else second=std::min(second,child.disproof);
            }
            n.proof=best;n.disproof=total;
            if(!best||!total||best>=a||total>=d) break;
            Node& child=nodes[choice];
            Board next=play(b,child.m);
            prove(child,next,ply+1,d-total+child.proof,std::min(a,second+1));
        }
    }
    /// 攻めは最短、受けは最長の証明済み分岐をたどる。
    std::vector<Move> trace(const Node& n,bool attack)const{
        std::vector<Move> best;
        for(int i=n.head;i<n.head+n.size;i++){
            const Node& child=nodes[i];
            if(attack&&child.disproof!=0) continue;
            auto branch=trace(child,!attack);
            if(best.empty()||(attack?branch.size()+1<best.size():branch.size()+1>best.size())){
                best=std::move(branch);best.insert(best.begin(),child.m);
            }
        }
        return best;
    }
};
}
Proof solve(const Board& b,const std::function<bool()>& stop,int cap){
    Proof result;
    if(cap<=1) return result;
    Tree tree(stop,cap);
    for(int depth=63;depth>0;){
        tree.limit=depth;
        tree.nodes.clear();
        tree.nodes.emplace_back();
        auto& root=tree.nodes.front();
        tree.prove(root,b,0,Infinity,Infinity);
        if(tree.aborted) break;
        if(root.proof){
            if(!tree.bounded&&!root.disproof&&result.state==Unknown) result.state=No;
            break;
        }
        result.line=tree.trace(root,true);
        result.state=Yes;
        depth=int(result.line.size())-2;
    }
    result.nodes=cap-tree.cap;
    return result;
}
}
