#pragma once
#include <atomic>
#include <bit>
#include <chrono>
#include <cstdint>
#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace minamo {
using Bits = __uint128_t;
constexpr Bits bit(int s) { return Bits{1} << s; }
constexpr Bits Board = bit(81)-1;
/// 最下位のマスを取り除き、その番号を返す。引数は空でない集合。
inline int pop(Bits& b) {
    uint64_t lo=uint64_t(b);
    int s=lo ? std::countr_zero(lo) : 64+std::countr_zero(uint64_t(b>>64));
    b&=b-1;
    return s;
}
constexpr int Black=0, White=1, None=81;
enum Kind : uint8_t { Empty, Pawn, Lance, Knight, Silver, Bishop, Rook, Gold, King,
                      Tokin, ProLance, ProKnight, ProSilver, Horse, Dragon };
constexpr int kind(int pc) { return pc & 15; }
constexpr int owner(int pc) { return pc >> 4; }
constexpr int piece(int side,int t) { return t | (side<<4); }
constexpr int original(int t) { return t>King ? t-8 : t; }
constexpr int dir(int side) { return side ? 9 : -9; }
constexpr int orient(int s,int side) { return side ? 80-s : s; }
constexpr int price[]={0,100,300,340,470,810,980,550,20000,565,555,540,545,1100,1280};
constexpr int Mate=31000, MateBound=30000;
constexpr std::string_view Initial="lnsgkgsnl/1r5b1/ppppppppp/9/9/9/PPPPPPPPP/1B5R1/LNSGKGSNL b - 1";

/// 9aから1iの行優先。駒種のビット3が成り（玉を除く）、ビット4が後手。
struct State {
    Bits side[2]{}, type[15]{};
    uint64_t key=0; // 手番を入れ替えるときは1をXORする。
    uint8_t sq[81]{}, stock[2][8]{}, king[2]{None,None};
    int turn=Black;
    /// 両軍の占有マスを返す。
    Bits occupied() const { return side[0]|side[1]; }
};

/// 着手0は無効。駒打ちの移動元は80+生駒種。
using Move=uint16_t;
constexpr Move encode(int a,int b,bool up=false) { return (a<<7)|b|(up<<14); }
constexpr int src(Move m) { return (m>>7)&127; }
constexpr int dst(Move m) { return m&127; }
constexpr bool promotes(Move m) { return m&16384; }
constexpr bool isDrop(Move m) { return src(m)>=81; }
constexpr int dropped(Move m) { return src(m)-80; }

/// 各探索ノードで使い回す手の一覧。
struct List {
    Move items[768];
    int count=0;
    /// 最初の手を指す。
    const Move* begin() const { return items; }
    /// 有効な手の末尾の直後を指す。
    const Move* end() const { return items+count; }
};

/// Tacticalは取りと成り。王手中は全回避手。Checksは王手のみ。
enum class Gen { All, Tactical, Checks };
bool load(std::string_view sfen,State& out);
std::string notation(Move m);
Bits attacks(int pc,int square,Bits occupied);
/// 指定の占有状態で target に利く by 側の盤上の駒を返す。取り除いた駒は除く。
Bits attackers(const State& s,int target,int by,Bits occupied);
bool attacked(const State& s,int target,int by);
bool checked(const State& s);
void legal(const State& s,List& out,Gen mode=Gen::All);
void apply(State& s,Move m);
bool canDeclare(const State& s);
int evaluate(const State& s);
Move opening(const State& s);

using Clock=std::chrono::steady_clock;
/// 履歴は初期局面と探索の根を含む。checkは手番玉が王手されているか。
struct Visit { uint64_t key; bool check; };
/// 期限は絶対時刻。nodesが0なら無制限。候補が空なら全合法手。
struct Limits {
    Clock::time_point soft=Clock::time_point::max(), hard=Clock::time_point::max();
    int depth=96;
    uint64_t nodes=0;
    std::vector<Move> allowed;
};
/// スコアは手番視点で歩100、詰みはMateから手数を引く。
struct Analysis {
    Move best=0;
    int score=0, depth=0;
    uint64_t nodes=0;
    std::vector<Move> pv;
};
using Report=std::function<void(const Analysis&)>;
void hashSize(int mib);
void newGame();
Analysis search(const State& s,std::span<const Visit> history,const Limits& limits,
                const std::atomic<bool>& stop,Report report={});
}
