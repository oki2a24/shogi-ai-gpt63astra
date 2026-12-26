#include "mate.h"
#include <algorithm>
#include <deque>
#include <unordered_map>

namespace minamo {
namespace {
constexpr int Infinite=100000000;
constexpr unsigned MaxNodes=2000000;

/// 各節点の証明数、反証数、連続する子の位置を保持する。
struct Node {
    int pn=1, dn=1;
    unsigned first=0;
    uint16_t count=0, choice=0;
    Move move=0;
    uint8_t length=0;
};

/// 連続王手に限った深さ優先証明数探索。合流する局面も経路ごとに保持する。
class Tree {
    std::deque<Node> nodes{1};
    Clock::time_point deadline;
    const std::atomic<bool>& cancel;
    int horizon;
    std::vector<uint64_t> path;
    bool interrupted=false, truncated=false;
    uint64_t inspected=0;

    bool expired() {
        if (cancel.load(std::memory_order_relaxed) || Clock::now()>=deadline)
            interrupted=true;
        return interrupted;
    }

    void expand(const State& s,Node& n,int ply) {
        ++inspected;
        bool attack=ply%2==0;
        if (std::find(path.begin(),path.end(),s.key)!=path.end()) {
            n.pn=Infinite;
            n.dn=0;
            return;
        }
        List list;
        legal(s,list,attack ? Gen::Checks : Gen::All);
        if (!list.count) {
            n.pn=attack ? Infinite : 0;
            n.dn=attack ? 0 : Infinite;
            return;
        }
        if (ply>=horizon) {
            truncated=true;
            n.pn=Infinite;
            n.dn=0;
            return;
        }
        if (nodes.size()+list.count>MaxNodes) {
            interrupted=true;
            return;
        }

        // 接触王手と成り、玉方の捕獲を同じ証明数の候補の中で先に読む。
        Bits ring=attack ? attacks(King,s.king[s.turn^1],0) : 0;
        auto priority=[&](Move m) {
            int capture=s.sq[dst(m)]!=0;
            if (!attack) return 4*capture+2*(src(m)==s.king[s.turn])+!isDrop(m);
            return 8*bool(ring&bit(dst(m)))+4*promotes(m)+2*capture+isDrop(m);
        };
        std::sort(list.items,list.items+list.count,[&](Move a,Move b){
            return priority(a)>priority(b);
        });
        n.first=unsigned(nodes.size());
        n.count=list.count;
        for (Move m:list) nodes.emplace_back().move=m;
    }

    // 攻方は王手を一つ証明すれば勝ち、玉方では全応手に対して証明が必要。
    // 最小の子と次点の差が次の再帰で使える探索量を決める。
    int update(Node& n,bool attack) {
        int minimum=Infinite, second=Infinite, total=0;
        for (int i=0;i<n.count;++i) {
            auto& c=nodes[n.first+i];
            int v=attack ? c.pn : c.dn;
            if (v<minimum) {
                second=minimum;
                minimum=v;
                n.choice=i;
            } else if (v<second) second=v;
            total=std::min(Infinite,total+(attack ? c.dn : c.pn));
        }
        n.pn=attack ? minimum : total;
        n.dn=attack ? total : minimum;
        if (n.pn==0) {
            if (!attack) {
                // 玉方はもっとも長く抵抗した手順を代表とする。
                for (int i=0;i<n.count;++i)
                    if (nodes[n.first+i].length>nodes[n.first+n.choice].length) n.choice=i;
            }
            n.length=nodes[n.first+n.choice].length+1;
        }
        return second;
    }

    void visit(const State& s,Node& n,int ply,int phi,int delta) {
        if (expired()) return;
        if (!n.count) {
            expand(s,n,ply);
            if (!n.count) return;
        }
        bool attack=ply%2==0;
        path.push_back(s.key);
        while (!interrupted) {
            int second=update(n,attack);
            if (n.pn>=phi || n.dn>=delta || expired()) break;
            Node& child=nodes[n.first+n.choice];
            int nextPhi=attack ? std::min(phi,second+1) : phi-n.pn+child.pn;
            int nextDelta=attack ? delta-n.dn+child.dn : std::min(delta,second+1);
            State next=s;
            apply(next,child.move);
            visit(next,child,ply+1,nextPhi,nextDelta);
        }
        path.pop_back();
    }

public:
    /// 実戦で既に3回現れた局面を、詰み手順で再び通らないようにする。
    Tree(std::span<const Visit> past,Clock::time_point until,const std::atomic<bool>& stop,int depth)
        :deadline(until),cancel(stop),horizon(std::clamp(depth,1,95)) {
        std::unordered_map<uint64_t,int> seen;
        for (size_t i=0;i+1<past.size();++i)
            if (++seen[past[i].key]==3) path.push_back(past[i].key);
    }

    /// 打ち切りと不詰を区別し、全応手を確認できた場合のみ手順を取り出す。
    Proof solve(const State& s) {
        visit(s,nodes.front(),0,Infinite,Infinite);
        Proof result;
        result.nodes=inspected;
        if (interrupted) return result;
        if (!nodes.front().pn) {
            result.verdict=Verdict::Won;
            unsigned i=0;
            while (nodes[i].count) {
                i=nodes[i].first+nodes[i].choice;
                result.pv.push_back(nodes[i].move);
            }
        } else if (!nodes.front().dn && !truncated) result.verdict=Verdict::Escaped;
        return result;
    }
};
}

/// 手番側からの詰みを証明する。攻方の玉が省略された局面も扱う。
Proof prove(const State& s,std::span<const Visit> past,Clock::time_point until,
            const std::atomic<bool>& stop,int horizon) {
    if (s.king[s.turn^1]==None || horizon<1 || stop || Clock::now()>=until) return {};
    Proof best=Tree(past,until,stop,horizon).solve(s);
    if (best.verdict!=Verdict::Won || best.pv.size()<=1) return best;

    // 証明数の小さい枝が最短とは限らない。時間に余裕があれば短い手数から
    // 証明し直す。期限や節点数の上限に達しても、最初に証明した手順を失わない。
    auto limit=std::min(until,Clock::now()+std::chrono::milliseconds(10));
    for (int d=1;d<int(best.pv.size()) && !stop && Clock::now()<limit;d+=2) {
        auto shorter=Tree(past,limit,stop,d).solve(s);
        best.nodes+=shorter.nodes;
        if (shorter.verdict==Verdict::Won) {
            best.pv=std::move(shorter.pv);
            break;
        }
    }
    return best;
}
}
