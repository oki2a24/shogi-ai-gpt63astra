#include "shogi.hpp"
#include <algorithm>
#include <cstdlib>

namespace shogi {
namespace {
// 駒の交換価値と、打つ場所を選べる持ち駒の価値を別に扱う。
constexpr int material[] = {
    0, 100, 300, 330, 460, 530, 800, 970, 15000,
    545, 535, 530, 530, 1080, 1250
};
constexpr int reserve[] = {0, 118, 325, 355, 490, 555, 850, 1010};

/// 盤端判定済みの近接駒の利き。馬・龍は走り以外の方向だけを含む。
struct Steps {
    uint8_t count = 0;
    uint8_t sq[8]{};
};

constexpr int dx[] = {-1, 1, -1, 1, 0, 0, -1, 1};
constexpr int dy[] = {-1,-1,  1, 1,-1, 1,  0, 0};

int positional(int t, int y, int x) {
    int center = 4 - std::abs(4-x);
    int advance = 8-y;
    switch (t) {
    case P:
        return (advance-2)*6 + (y <= 3 ? 13 : 0) + (y == 5 && x == 7 ? 8 : 0);
    case L: return y <= 3 ? 12 : 0;
    case N: return 5*center + (y <= 6 ? 18 : 0);
    case S: return 4*center + (y <= 7 ? 18 : 0) + (y <= 5 ? 8 : 0);
    case G: return 3*center + (y == 7 ? 14 : 0);
    case B: return y <= 2 ? 26 : 0;
    case R: return y <= 2 ? 36 : 0;
    case K: return 0;
    case H: case D: return y <= 2 ? 42 : 0;
    default: return 5*center + advance*6;
    }
}

/// 利きの終点、走り駒の最大歩数、玉との距離と配置点を初期化時に計算する。
struct Tables {
    Steps steps[2][D+1][81]{};
    uint8_t check_drop[2][81][8]{};
    uint8_t length[81][8]{};
    uint8_t distance[82][81]{};
    int16_t points[2][D+1][81]{};

    /// 先後の向きによる差は段と筋の反転で吸収する。
    Tables() {
        for (int s=0; s<81; ++s) {
            int x=s%9, y=s/9;
            auto inside = [](int a, int b) {
                return a>=0 && a<9 && b>=0 && b<9;
            };
            for (int d=0; d<8; ++d)
                for (int i=1; inside(x+dx[d]*i,y+dy[d]*i); ++i)
                    ++length[s][d];
            for (int k=0; k<81; ++k)
                distance[k][s] = std::max(std::abs(k%9-x),std::abs(k/9-y));
            distance[81][s] = 8; // 片玉の詰将棋では不在の玉への距離加点を無効にする。
            for (int c=0; c<2; ++c) {
                for (int t=P; t<=D; ++t) {
                    points[c][t][s] = (t == K ? 0 : material[t])
                        + positional(t,c ? 8-y : y,c ? 8-x : x);
                    auto& list=steps[c][t][s];
                    auto add = [&](int a,int b) {
                        a+=x;
                        b=y+sign(c)*b;
                        if (inside(a,b)) list.sq[list.count++]=9*b+a;
                    };
                    switch (t) {
                    case P: add(0,-1); break;
                    case N: add(-1,-2); add(1,-2); break;
                    case S: add(0,-1); add(-1,-1); add(1,-1); add(-1,1); add(1,1); break;
                    case G: case PP: case PL: case PN: case PS:
                        add(0,-1); add(-1,-1); add(1,-1); add(-1,0); add(1,0); add(0,1);
                        break;
                    case K: case H: case D:
                        for (int d=0; d<8; ++d)
                            if (t==K || (t==D)==(d<4)) add(dx[d],dy[d]);
                        break;
                    }
                }
                // 近接王手となる駒種を玉の周囲の空きマスごとにまとめる。
                // 歩は二歩や打ち歩詰めの可能性があるため加点しない。
                const auto& ring=steps[c][K][s];
                for (int i=0; i<ring.count; ++i) {
                    int a=ring.sq[i];
                    bool diagonal=a%9!=x && a/9!=y;
                    bool front=(a/9-y)*sign(c)<0;
                    int mask=1<<(diagonal ? B : R);
                    if (!diagonal || front) mask|=1<<G;
                    if (diagonal || front) mask|=1<<S;
                    if (!diagonal && front) mask|=1<<L;
                    check_drop[c][s][i]=mask;
                }
            }
        }
    }
};

const Tables tables;

// 飛角香の利きを遮蔽物まで数え、実際に移動できる空間を評価する。
int rays(const Position& p, int s, int first, int last, uint8_t* control) {
    int free=0;
    for (int d=first; d<last; ++d) {
        int dest=s;
        for (int n=tables.length[s][d]; n>0; --n) {
            dest += dy[d]*9 + dx[d];
            ++control[dest];
            if (p.board[dest]) break;
            ++free;
        }
    }
    return free;
}

// 玉自身の利きだけでは相手の持ち駒の打ち込みを防げない。
int safety(const Position& p, int c, const uint8_t control[][81], int phase) {
    int k=p.king[c];
    if (k<0) return 0;
    int rank=c ? 8-k/9 : k/9;
    int shelter=std::abs(k%9-4)*12 - std::max(0,7-rank)*25;
    int pressure=0, guarded=0, exits=0, drops=0;
    const auto& ring=tables.steps[c][K][k];
    for (int i=0; i<ring.count; ++i) {
        int s=ring.sq[i];
        int ours=control[c][s]-1;
        int theirs=control[c^1][s];
        guarded += ours>0;
        if (theirs) {
            if (!ours && !p.board[s]) drops |= tables.check_drop[c][k][i];
            pressure += 8 + (theirs>ours ? 12 : 0) + (theirs>1 ? 14 : 0);
            if (sign(c)*p.board[s]<0) pressure += 14;
        } else if (!p.board[s]) ++exits;
    }
    const auto& hand=p.hand[c^1];
    int threat=0;
    if (drops) {
        for (int t=L; t<=R; ++t)
            if ((drops&(1<<t)) && hand[t]) {
                threat=26 + 19*std::max(0,2-exits);
                break;
            }
    }
    // 桂の王手は玉から離れているため、攻め方の利きがない場所にも打てる。
    if (hand[N]) {
        const auto& checks=tables.steps[c][N][k];
        for (int i=0; i<checks.count; ++i) {
            int s=checks.sq[i];
            if (!p.board[s] && !control[c][s]) {
                threat+=16 + 8*std::max(0,2-exits);
                break;
            }
        }
    }
    return shelter*(32-phase)/32 + guarded*6 - pressure*(16+phase)/16 - threat;
}
}

/// 歩を100とする駒種ごとの基本価値を返す。
int value(int t) { return material[t]; }

/// 駒割、配置、玉の守りと攻めの利きを合算し、手番側の視点で返す。
int evaluate(const Position& p) {
    uint8_t control[2][81]{};
    int scores[2]{};
    int phase=0;
    const auto* black=tables.distance[p.king[BLACK]<0 ? 81 : p.king[BLACK]];
    const auto* white=tables.distance[p.king[WHITE]<0 ? 81 : p.king[WHITE]];
    for (int s=0; s<81; ++s) {
        int piece=p.board[s];
        if (!piece) continue;
        int t=std::abs(piece), c=piece<0;
        int score=tables.points[c][t][s];
        const auto& steps=tables.steps[c][t][s];
        for (int i=0; i<steps.count; ++i) ++control[c][steps.sq[i]];
        int own=c ? white[s] : black[s];
        int enemy=c ? black[s] : white[s];
        if (t==G || t==S || (t>=PP && t<=PS)) {
            constexpr int guard[] = {0, 34, 20, 6, 0, 0, 0, 0, 0};
            constexpr int assault[] = {0, 75, 53, 27, 12, 6, 0, 0, 0};
            score += guard[own] + assault[enemy];
        } else if (t==B || t==H) {
            score += 5*rays(p,s,0,4,control[c]);
        } else if (t==R || t==D) {
            score += 4*rays(p,s,4,8,control[c]);
        } else if (t==L) {
            score += 2*rays(p,s,4+c,5+c,control[c]);
        }
        if (t>=PP) {
            phase += t>=H ? 4 : 2;
            if (t>=H) score += std::max(0,6-enemy)*11;
        }
        scores[c]+=score;
    }
    for (int c=0; c<2; ++c) {
        for (int t=P; t<=R; ++t) {
            int count=p.hand[c][t];
            scores[c] += count*reserve[t];
            phase += count*(t>=B ? 4 : t>=L ? 2 : 1);
        }
    }
    phase=std::min(phase,16);
    for (int c=0; c<2; ++c)
        scores[c] += safety(p,c,control,phase);
    for (int s=0; s<81; ++s) {
        int t=std::abs(p.board[s]);
        if (!t || t==K) continue;
        int c=p.board[s]<0;
        if (control[c^1][s] && !control[c][s])
            scores[c] -= 12 + material[t]/12;
    }
    return std::clamp(scores[p.side]-scores[p.side^1],-26000,26000);
}
}
