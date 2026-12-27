#include "mate.hpp"
#include <algorithm>

namespace dawn {
namespace {
constexpr int Infinite=1000000000, Horizon=63;

/// 攻方の証明数と反証数。子の範囲を連続した添字で持つ。
struct Node {
    Move move=0;
    int prove=1,refute=1,begin=0,end=0;
    int next=0,length=0;
};

/// 経路ごとに異なる応手を保持するため、循環の判定は現在の経路に限る。
class Tree {
    std::vector<Node> tree;
    Key route[Horizon+1]{};
    const Path &history;
    const std::function<bool()> &stop;
    int maxNodes,limit;
    bool interrupted=false,incomplete=false;

    bool repeated(Key key,int depth) const {
        for (int i=depth-2;i>=0;i-=2) if (key==route[i]) return true;
        int count=0;
        for (const auto &item:history) if (item.key==key && ++count==3) return true;
        return false;
    }

    void expand(int id,const Board &b,int depth) {
        auto &n=tree[id];
        bool attack=depth%2==0;
        List all;
        generate(b,all);
        if (!attack&&!all.size) {
            n.prove=0; n.refute=Infinite;
            return;
        }
        if (depth>=limit||(depth&&repeated(b.key,depth))) {
            incomplete=true;
            n.prove=Infinite; n.refute=0;
            return;
        }
        n.begin=int(tree.size());
        int target=b.king[1-b.turn];
        Mask rays=cross(target,0)|diagonal(target,0);
        for (auto m:all) {
            if (attack) {
                // 移動元が玉の射線上なら開き王手の可能性がある。
                if (drop(m)||!(rays&bit(from(m)))) {
                    if (!(reach((1-b.turn)*16+b.after(m),target,0)&bit(to(m)))) continue;
                }
                if (!play(b,m).check) continue;
            }
            if (int(tree.size())>=maxNodes) {interrupted=true; return;}
            tree.push_back(Node{m});
        }
        n.end=int(tree.size());
        if (n.end==n.begin) {n.prove=Infinite; n.refute=0;}
    }

    void recalc(int id,bool attack) {
        Node &n=tree[id];
        int smallest=Infinite,sum=0,choice=n.begin;
        for (int i=n.begin;i<n.end;i++) {
            auto &v=tree[i];
            int rank=attack?v.prove:v.refute;
            if (rank<smallest) {smallest=rank; choice=i;}
            sum=std::min(Infinite,sum+(attack?v.refute:v.prove));
        }
        n.prove=attack?smallest:sum;
        n.refute=attack?sum:smallest;
        if (!n.prove&&!attack) {
            for (int i=n.begin;i<n.end;++i)
                if (tree[i].length>tree[choice].length) choice=i;
        }
        n.next=choice;
        n.length=tree[choice].length+1;
    }

    void deepen(int id,const Board &b,int depth,int proofLimit,int refuteLimit) {
        route[depth]=b.key;
        Node &node=tree[id];
        bool attack=depth%2==0;
        if (!node.begin) {
            if (stop&&stop()) {interrupted=true; return;}
            expand(id,b,depth);
            if (interrupted||!node.prove||!node.refute) return;
            recalc(id,attack);
        }
        while (node.prove<proofLimit&&node.refute<refuteLimit&&node.prove&&node.refute) {
            int selected=node.next,second=Infinite;
            for (int j=node.begin;j<node.end;++j) if (j!=selected)
                second=std::min(second,attack?tree[j].prove:tree[j].refute);
            auto &child=tree[selected];
            int p=attack?std::min(proofLimit,second+1):proofLimit-node.prove+child.prove;
            int q=attack?refuteLimit-node.refute+child.refute:std::min(refuteLimit,second+1);
            deepen(selected,play(b,child.move),depth+1,p,q);
            if (interrupted) return;
            recalc(id,attack);
        }
    }
public:
    /// 固定上限までの領域を確保し、節点への参照を安定させる。
    Tree(const Path &h,const std::function<bool()> &abort,int capacity,int depth=Horizon):
        history(h),stop(abort),maxNodes(std::clamp(capacity,1,2000000)),limit(depth) {
        tree.reserve(maxNodes);
        tree.emplace_back();
    }
    /// 深さ優先証明数探索を行い、深さ不足や中断は不明として返す。
    Proof run(const Board &b) {
        deepen(0,b,0,Infinite,Infinite);
        Proof result;
        result.nodes=int(tree.size());
        if (interrupted) return result;
        if (!tree[0].prove) {
            result.verdict=Verdict::Mate;
            for (int i=tree[0].next;i;i=tree[i].next) result.line.push_back(tree[i].move);
        } else if (!tree[0].refute&&!incomplete) result.verdict=Verdict::Escape;
        return result;
    }
};
}

Proof solve(const Board &b,const Path &h,const std::function<bool()> &abort,int capacity) {
    Proof best=Tree(h,abort,capacity).run(b);
    int used=best.nodes;
    // 証明を保持したまま、残りの節点でより短い抵抗限界を調べる。
    while (best.line.size()>1&&used<capacity&&(!abort||!abort())) {
        Proof shorter=Tree(h,abort,capacity-used,int(best.line.size())-2).run(b);
        used+=shorter.nodes;
        if (shorter.verdict!=Verdict::Mate) break;
        best=std::move(shorter);
    }
    best.nodes=used;
    return best;
}
}
