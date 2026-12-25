#pragma once
#include <atomic>
#include <chrono>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace shogi {
enum { BLACK=0, WHITE=1 };
enum Piece { EMPTY, P, L, N, S, G, B, R, K, PP, PL, PN, PS, H, D };
constexpr int base(int t) { return t < PP ? t : t <= PS ? t-8 : t-7; }
constexpr int promote(int t) { return t <= S ? t+8 : t+7; }
constexpr int sign(int side) { return side ? -1 : 1; }
constexpr int MATE=30000;
constexpr char START[]="lnsgkgsnl/1r5b1/ppppppppp/9/9/9/PPPPPPPPP/1B5R1/LNSGKGSNL b - 1";

/// 盤上は9a=0から1i=80までの行優先。先手の駒は正、後手は負。
struct Position {
    int8_t board[81]{};
    uint8_t hand[2][8]{};
    int king[2]{-1,-1};
    int side=BLACK;
    uint64_t key=0;
};

/// 移動元は駒打ちのとき81+駒種。0は無効手。
using Move=uint16_t;
constexpr Move move(int src,int dst,bool up=false) { return (src<<7)|dst|(up<<14); }
constexpr int from(Move m) { return (m>>7)&127; }
constexpr int to(Move m) { return m&127; }
constexpr bool promotion(Move m) { return m&16384; }
constexpr bool drop(Move m) { return from(m)>81; }

/// 合法手集合。生成ごとに長さを初期化する。
struct Moves {
    Move data[768];
    int size=0;
    /// 先頭の手を指す。
    const Move* begin() const { return data; }
    /// 最後の手の直後を指す。
    const Move* end() const { return data+size; }
};

bool parse_sfen(const std::string&, Position&);
std::string usi(Move);
bool in_check(const Position&);
bool attacked(const Position&, int square, int by_side);
void generate(const Position&, Moves&, bool tactical=false);
void generate_checks(const Position&, Moves&);
void play(Position&, Move);
bool declare_win(const Position&);

int evaluate(const Position&);
int value(int piece);
Move book(const Position&);

using Clock=std::chrono::steady_clock;
/// 棋譜の各局面。初期局面と探索開始局面を含む。
struct Record { uint64_t key; bool check; };
/// 探索上限。期限は絶対時刻、ノード数0は無制限。
struct Limits {
    Clock::time_point soft=Clock::time_point::max(), hard=Clock::time_point::max();
    int depth=64;
    uint64_t nodes=0;
    std::vector<Move> allowed;
};
/// 完了した反復の結果。スコアは手番側の歩を100とする。
struct Result {
    Move best=0;
    int score=0, depth=0;
    uint64_t nodes=0;
    std::vector<Move> pv;
};
using Info=std::function<void(const Result&)>;
void resize_hash(int mb);
void clear_hash();
Result search(const Position&, const std::vector<Record>&, const Limits&,
              const std::atomic<bool>& stop, Info info={});
}
