#include "mate.hpp"
#include <algorithm>
#include <cstdlib>
#include <unordered_map>

namespace shogi {
namespace {
/// 詰みを証明できなかった局面のみを保存する。持ち駒と手番もキーに含む。
struct Reject {
    uint64_t key=0;
    int depth=0;
    Proof status=Proof::Unknown;
};

/// 王手とそれに対する応手を交互に読む。勝ち手順は子から親へ逆順に積む。
struct Solver {
    Clock::time_point deadline;
    const std::atomic<bool>& stop;
    std::vector<Reject> table;
    std::vector<uint64_t> blocked;
    uint64_t nodes=0;
    bool aborted=false;

    /// 探索を中断した部分木は証明にも置換表にも使わない。
    bool expired() {
        return aborted = (stop.load(std::memory_order_relaxed) || Clock::now()>=deadline);
    }

    /// 攻方は一つでも勝つ王手を、玉方は全応手の中の最長の抵抗を探す。
    Proof visit(const Position& p, int depth, bool attack, std::vector<Move>& line) {
        if (expired()) return Proof::Unknown;
        ++nodes;
        // 手順中の循環と実戦の4回目は、先の詰みを保証できない。
        if (std::find(blocked.begin(),blocked.end(),p.key)!=blocked.end())
            return Proof::Unknown;
        auto& memo=table[(p.key>>1)&(table.size()-1)];
        if (memo.key==p.key && memo.depth && (memo.status==Proof::Escape || memo.depth>=depth))
            return memo.status;

        Moves moves;
        generate(p,moves);
        if (!attack && !moves.size) return Proof::Mate;
        if (!depth) return Proof::Unknown;

        // 攻方は接触王手と成りを、玉方は捕獲と玉の移動を先に調べる。
        int king=p.king[p.side^1];
        auto order=[&](Move m) {
            int sq=to(m);
            if (!attack) return 4*(p.board[sq]!=0)+2*(from(m)==p.king[p.side])+!drop(m);
            bool near=std::abs(sq/9-king/9)<=1 && std::abs(sq%9-king%9)<=1;
            return 4*near+2*promotion(m)+(p.board[sq]!=0);
        };
        int n=0;
        for (Move m:moves) {
            if (attack) {
                Position q=p;
                play(q,m);
                if (!in_check(q)) continue;
            }
            moves.data[n++]=m;
        }
        std::sort(moves.data,moves.data+n,[&](Move a,Move b){ return order(a)>order(b); });
        Proof status=attack ? Proof::Escape : Proof::Mate;
        for (int i=0;i<n;++i) {
            Move m=moves.data[i];
            Position q=p;
            play(q,m);
            std::vector<Move> child;
            blocked.push_back(p.key);
            Proof result=visit(q,depth-1,!attack,child);
            blocked.pop_back();
            if (aborted) return Proof::Unknown;
            if (result==Proof::Mate) {
                if (attack || child.size()+1>line.size()) {
                    child.push_back(m);
                    line=std::move(child);
                }
                if (attack) return Proof::Mate;
            } else if (!attack) {
                status=result;
                break;
            } else if (result==Proof::Unknown) {
                status=result;
            }
        }
        if (status!=Proof::Mate) memo={p.key,depth,status};
        return status;
    }
};
}

/// 奇数手で反復し、全合法応手への詰みが確認できた手順だけを返す。
MateResult solve_mate(const Position& p, int depth, Clock::time_point deadline,
                      const std::atomic<bool>& stop, const std::vector<Record>& history) {
    if (depth<1 || stop || Clock::now()>=deadline || p.king[p.side^1]<0) return {};
    Solver solver{deadline,stop,std::vector<Reject>(depth<=5 ? 2048 : 65536),{}};
    solver.blocked.reserve(depth+1);
    std::unordered_map<uint64_t,int> counts;
    for (const Record& record:history)
        if (++counts[record.key]==3) solver.blocked.push_back(record.key);
    MateResult result;
    for (int d=1;d<=depth;d+=2) {
        result.status=solver.visit(p,d,true,result.line);
        if (result.status!=Proof::Unknown || solver.aborted) break;
    }
    result.nodes=solver.nodes;
    std::reverse(result.line.begin(),result.line.end());
    return result;
}
}
