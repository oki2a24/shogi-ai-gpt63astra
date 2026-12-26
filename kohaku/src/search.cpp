#include "shogi.hpp"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <memory>

namespace shogi {
namespace {
constexpr int MAX_PLY = 128;
constexpr int INF = MATE + 1;
constexpr int NEAR_MATE = MATE - MAX_PLY;

enum Bound { NONE, EXACT, LOWER, UPPER };

/// 1局面を16バイトで格納し、同じ索引には深い読みを優先して2局面保持する。
struct Entry {
    uint64_t key;
    Move best;
    int16_t score, eval;
    uint8_t depth, bound;
};
using Bucket = std::array<Entry, 2>;
std::vector<Bucket> table(32768);

Entry& probe(uint64_t key) {
    auto& pair = table[(uint64_t(uint32_t(key))*table.size()) >> 32];
    if (pair[0].key == key) return pair[0];
    if (pair[1].key == key) return pair[1];
    return !pair[0].bound || pair[0].depth <= pair[1].depth ? pair[0] : pair[1];
}

// 詰みまでの距離だけは根からの深さではなく、その局面を基準に保存する。
int offset_mate(int score, int ply) {
    if (score >= NEAR_MATE) return score + ply;
    if (score <= -NEAR_MATE) return score - ply;
    return score;
}

int gain(const Position& p, Move m) {
    int victim = std::abs(p.board[to(m)]);
    int v = value(victim) + value(base(victim));
    if (promotion(m)) {
        int t = std::abs(p.board[from(m)]);
        v += value(promote(t)) - value(t);
    }
    return v;
}

/// 一手ごとの局面固有の作業領域。読みの深さに対してスタックを消費しない。
struct Frame {
    Moves moves;
    Move pv[MAX_PLY];
    int priority[768];
    Move killer[2]{};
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
    int history[2][89][81]{};

    int priority(const Position& p, Move m, Move preferred, const Frame& f) const {
        if (m == preferred) return 1000000;
        if (p.board[to(m)] || promotion(m)) {
            int attacker = std::abs(p.board[from(m)]);
            return 100000 + 16*gain(p,m) - (attacker == K ? 0 : value(attacker));
        }
        if (m == f.killer[0]) return 60000;
        if (m == f.killer[1]) return 50000;
        int score = history[p.side][from(m)][to(m)];
        int k = p.king[p.side^1], s = to(m);
        if (k >= 0) {
            int dist = std::max(std::abs(k/9-s/9), std::abs(k%9-s%9));
            if (dist <= 2) score += (3-dist)*200;
        }
        return score;
    }

    // 最初の数手で枝が刈れることが多いため、必要になった順に最大値を取り出す。
    Move next_move(Frame& f, int i) {
        int top = i;
        for (int j=i+1; j<f.moves.size; ++j)
            if (f.priority[j] > f.priority[top]) top = j;
        std::swap(f.priority[i], f.priority[top]);
        std::swap(f.moves.data[i], f.moves.data[top]);
        return f.moves.data[i];
    }

    void reward(const Position& p, Frame& f, int i, int depth) {
        Move m = f.moves.data[i];
        if (m != f.killer[0]) {
            f.killer[1] = f.killer[0];
            f.killer[0] = m;
        }
        // 直近の成功と失敗を、上限が一定の履歴点に反映する。
        int bonus = std::min(2000, 12*depth*depth);
        for (int j=0; j<=i; ++j) {
            Move q = f.moves.data[j];
            if (p.board[to(q)] || promotion(q)) continue;
            int& h = history[p.side][from(q)][to(q)];
            int delta = j==i ? bonus : -bonus/2;
            h += delta - h*std::abs(delta)/8192;
        }
    }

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

    // 合駒できない駒打ちに絞る。接触王手には支えが必要だが、桂なら玉で取れない。
    Move drop_mate(const Position& p, int ply) {
        int us = p.side, king = p.king[us^1];
        if (king < 0) return 0;
        const auto& hand = p.hand[us];
        auto mates = [&](Move m) {
            if (expired()) {
                aborted = true;
                return false;
            }
            Position q = p;
            play(q, m);
            ++nodes;
            Moves& replies = stack[ply+1].moves;
            generate(q, replies);
            return !replies.size;
        };
        int x = king%9, y = king/9;
        int rank = y + 2*sign(us);
        if (hand[N] && unsigned(rank)<9) {
            for (int file : {x-1,x+1}) {
                if (unsigned(file)>=9) continue;
                int sq = rank*9+file;
                Move m = move(81+N,sq);
                if (!p.board[sq] && mates(m)) return m;
            }
        }
        if (!(hand[G] || hand[S] || hand[R] || hand[B] || hand[L])) return 0;
        for (int dy=-1; dy<=1; ++dy) {
            if (unsigned(y+dy)>=9) continue;
            for (int dx=-1; dx<=1; ++dx) {
                if (unsigned(x+dx)>=9) continue;
                int sq = king+dy*9+dx;
                if (p.board[sq]) continue;
                bool diagonal = dx && dy;
                int front = dy*sign(us);
                int slider = diagonal ? B : R;
                // 同じマスへの接触王手はどの駒も合駒不能だが、逃げ道への利きは異なる。
                int gold = (!diagonal || front==1) && hand[G] ? G : 0;
                int silver = (diagonal || front==1) && hand[S] ? S : 0;
                int lance = !dx && front==1 && hand[L] ? L : 0;
                if (!hand[slider] && !gold && !silver && !lance) continue;
                if (!attacked(p,sq,us)) continue;
                for (int t : {gold,silver,hand[slider] ? slider : 0,lance}) {
                    if (!t) continue;
                    Move m = move(81+t,sq);
                    if (mates(m)) return m;
                }
            }
        }
        return 0;
    }

    int visit(const Position& p, int depth, int ply, int alpha, int beta,
              bool check, int floor, int extensions) {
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
        const int originalAlpha = alpha;
        bool pv = beta > alpha+1;
        bool quiet = depth <= 0;
        // 深さ0では駒打ちの即詰みを調べるため、取り合い途中の値で代用できない。
        int required = std::max(depth+1, 0);
        const Entry hit = probe(p.key);
        bool found = hit.bound && hit.key == p.key;
        if (found && ply && !pv && hit.depth >= required) {
            int score = offset_mate(hit.score, -ply);
            if (hit.bound == EXACT || (hit.bound == LOWER && score >= beta) ||
                (hit.bound == UPPER && score <= alpha)) return score;
        }
        Move preferred = found ? hit.best : 0;
        if (!ply && first) preferred = first;
        int eval = found ? hit.eval : check ? 0 : evaluate(p);
        // パスを仮定してなお優勢ならその枝を省く。仮想局面より前は千日手に数えない。
        if (!pv && !check && depth >= 3 && floor < start+ply && eval >= beta &&
            std::abs(beta) < NEAR_MATE && ply < MAX_PLY) {
            Position pass = p;
            pass.side ^= 1;
            pass.key ^= 1;
            int reduced = depth - 3 - depth/5;
            int score = -visit(pass, reduced, ply+1, -beta, 1-beta, false, start+ply+1, extensions);
            if (aborted) return 0;
            if (score >= beta && score < NEAR_MATE) return score;
        }
        int best = -INF;
        Move bestMove = 0;
        if (quiet && !check) {
            best = eval;
            if (best >= beta) return best;
            if (!depth && ply < MAX_PLY) {
                if (Move mate = drop_mate(p,ply)) {
                    f.pv[0] = mate;
                    f.length = 1;
                    return MATE-ply-1;
                }
                if (aborted) return 0;
            }
            alpha = std::max(alpha, best);
        }
        if (ply) generate(p, f.moves, quiet);
        if (!f.moves.size) return best == -INF ? ply-MATE : best;
        if (ply >= MAX_PLY || depth <= -14) return evaluate(p);
        // 少数の王手回避は通常の分岐より先まで追う。長い連続王手は上限で抑える。
        int extend = check && f.moves.size <= 2 && !quiet && extensions < 3;
        int nextDepth = depth-1+extend;
        for (int i=0; i<f.moves.size; ++i)
            f.priority[i] = priority(p, f.moves.data[i], preferred, f);

        for (int i=0; i<f.moves.size; ++i) {
            Move m = next_move(f,i);
            Position q = p;
            play(q, m);
            bool givesCheck = in_check(q);
            if (quiet && !check && !givesCheck && eval + gain(p,m) + 270 < alpha)
                continue;
            auto child = [&](int d, int hi) {
                return -visit(q, d, ply+1, -hi, -alpha, givesCheck, floor, extensions+extend);
            };
            int score;
            if (!i) score = child(nextDepth, beta);
            else {
                // 後順位の静かな手を浅く試し、改善の見込みがあれば本来の深さで再探索する。
                int reduce = 0;
                if (depth >= 3 && i >= (pv ? 5 : 3) && !check && !givesCheck &&
                    !p.board[to(m)] && !promotion(m) && f.priority[i] < 2000) {
                    reduce = 1 + (i>=12) + (depth>=6) + (i>=32) - (pv && depth>=5);
                    reduce = std::min(reduce, depth-2);
                }
                score = child(nextDepth-reduce, alpha+1);
                if (!aborted && reduce && score > alpha)
                    score = child(nextDepth, alpha+1);
                if (!aborted && score > alpha && score < beta)
                    score = child(nextDepth, beta);
            }
            if (aborted) return 0;
            f.dependent |= stack[ply+1].dependent;
            if (score > best) {
                best = score;
                bestMove = m;
                f.pv[0] = m;
                const Frame& next = stack[ply+1];
                std::copy_n(next.pv, next.length, f.pv+1);
                f.length = next.length+1;
                if (!ply) first = m;
                alpha = std::max(alpha, best);
                if (alpha >= beta || best == MATE-ply-1) {
                    if (!quiet && !p.board[to(m)] && !promotion(m))
                        reward(p, f, i, depth);
                    break;
                }
            }
        }
        // 千日手や候補手制限に依存する値は他の経路で再利用できない。
        if (!f.dependent && (ply || limits.allowed.empty())) {
            Entry& slot = probe(p.key);
            Bound bound = best >= beta ? LOWER : best <= originalAlpha ? UPPER : EXACT;
            if (slot.key != p.key || slot.depth <= required || bound == EXACT)
                slot = {p.key, bestMove, int16_t(offset_mate(best,ply)), int16_t(eval),
                        uint8_t(required), uint8_t(bound)};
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
            int score = visit(p, d, 0, -INF, INF, check, 0, 0);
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

/// 指定したメガバイト数に合わせて置換表を確保し直す。
void resize_hash(int mb) {
    table = std::vector<Bucket>(size_t(std::max(1,mb))*1024*1024/sizeof(Bucket));
}

/// 新しい対局の開始時に前局の探索結果を破棄する。
void clear_hash() {
    std::fill(table.begin(), table.end(), Bucket{});
}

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
