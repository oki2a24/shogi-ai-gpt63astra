#include "shogi.hpp"
#include <algorithm>
#include <cstdlib>
#include <memory>

namespace shogi {
namespace {
constexpr int MAX_PLY = 128;
constexpr int INF = MATE + 1;
constexpr int NEAR_MATE = MATE - MAX_PLY;

/// 一手ごとの局面固有の作業領域。読みの深さに対してスタックを消費しない。
struct Frame {
    Moves moves;
    Move pv[MAX_PLY];
    int length = 0;
    bool dependent = false;
};

/// 一回の思考の間だけ保持する読み筋、反復の深さ、局面履歴、停止状態。
class Search {
    const Limits& limits;
    const std::atomic<bool>& stop;
    std::unique_ptr<Frame[]> stack{new Frame[MAX_PLY+1]};
    std::vector<Record> path;
    int start;
    bool aborted = false;
    uint64_t nodes = 0;
    Move first = 0;

    bool expired() const {
        return stop.load(std::memory_order_relaxed) ||
               (limits.nodes && nodes >= limits.nodes) || Clock::now() >= limits.hard;
    }

    // 同一局面の最初の出現から現在まで、どちらが毎回王手したかを調べる。
    int repetition(int ply, int floor) const {
        int end = start + ply;
        int matches = 0;
        for (int i=end-4; i>=floor; i-=2) {
            if (path[i].key != path[end].key || ++matches != 3) continue;
            bool us = true, them = true;
            for (int j=i+1; j<=end; j+=2) {
                us &= path[j].check;
                them &= path[j+1].check;
            }
            if (us != them) return us ? ply-MATE : MATE-ply;
            return 0;
        }
        return INF;
    }

    int visit(const Position& p, int depth, int ply, int alpha, int beta,
              bool check, int floor) {
        if (expired()) {
            aborted = true;
            return 0;
        }
        ++nodes;
        Frame& f = stack[ply];
        f.length = 0;
        f.dependent = false;
        path[start+ply] = {p.key, check};
        if (ply) {
            int repeated = repetition(ply, floor);
            if (repeated != INF) {
                f.dependent = true;
                return repeated;
            }
            if (declare_win(p)) return MATE-ply;
            alpha = std::max(alpha, ply-MATE);
            beta = std::min(beta, MATE-ply-1);
            if (alpha >= beta) return alpha;
        }
        bool quiet = depth <= 0;
        int best = -INF;
        if (quiet && !check) {
            best = evaluate(p);
            if (best >= beta) return best;
            alpha = std::max(alpha, best);
        }
        if (ply) generate(p, f.moves, quiet);
        if (!f.moves.size) return best == -INF ? ply-MATE : best;
        if (ply >= MAX_PLY || depth <= -14) return evaluate(p);

        for (int i=0; i<f.moves.size; ++i) {
            Move m = f.moves.data[i];
            Position q = p;
            play(q, m);
            bool givesCheck = in_check(q);
            auto child = [&](int lo, int hi) {
                return -visit(q, depth-1, ply+1, -hi, -lo, givesCheck, floor);
            };
            int score;
            if (!i) score = child(alpha, beta);
            else {
                score = child(alpha, alpha+1);
                if (!aborted && score > alpha && score < beta)
                    score = child(alpha, beta);
            }
            if (aborted) return 0;
            f.dependent |= stack[ply+1].dependent;
            if (score > best) {
                best = score;
                f.pv[0] = m;
                const Frame& next = stack[ply+1];
                std::copy_n(next.pv, next.length, f.pv+1);
                f.length = next.length+1;
                if (!ply) first = m;
                alpha = std::max(alpha, best);
                if (alpha >= beta || best == MATE-ply-1) break;
            }
        }
        return best;
    }

public:
    /// 履歴が空の場合も探索の開始局面を1回目と数える。
    Search(const std::vector<Record>& history, const Limits& l, const std::atomic<bool>& s)
        : limits(l), stop(s), path(history), start(path.empty() ? 0 : int(path.size())-1) {
        path.resize(start+MAX_PLY+1);
    }

    /// 深さごとの読みを完了した時点でのみ GUI に結果を通知する。
    Result run(const Position& p, const Moves& moves, const Info& info) {
        auto& root = stack[0].moves;
        root.size = moves.size;
        std::copy_n(moves.data, moves.size, root.data);
        first = moves.data[0];
        Result result;
        bool check = in_check(p);
        for (int d=1; d<=limits.depth && d<MAX_PLY; ++d) {
            int score = visit(p, d, 0, -INF, INF, check, 0);
            if (aborted) break;
            const Frame& f = stack[0];
            result = {first, score, d, nodes, {f.pv, f.pv+f.length}};
            if (info) info(result);
            if (std::abs(score) >= NEAR_MATE || Clock::now() >= limits.soft) break;
        }
        if (!result.best) result.best = first;
        result.nodes = nodes;
        return result;
    }
};
} // namespace

void resize_hash(int) {}
void clear_hash() {}

/// 探索に入る前に許可された合法手を確保し、途中で中止しても必ず一手を返す。
Result search(const Position& p, const std::vector<Record>& history, const Limits& limits,
              const std::atomic<bool>& stop, Info info) {
    Moves root;
    generate(p, root);
    const auto& allowed = limits.allowed;
    if (!allowed.empty()) {
        root.size = int(std::remove_if(root.data, root.data+root.size, [&](Move m) {
            return std::find(allowed.begin(), allowed.end(), m) == allowed.end();
        }) - root.data);
    }
    Result fallback;
    if (!root.size) {
        fallback.score = -MATE;
        return fallback;
    }
    if (stop.load(std::memory_order_relaxed) || Clock::now() >= limits.hard) {
        fallback.best = root.data[0];
        return fallback;
    }
    return Search(history, limits, stop).run(p, root, info);
}
} // namespace shogi
