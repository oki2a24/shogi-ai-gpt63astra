#pragma once
#include <bit>
#include <cstdint>
#include <stdexcept>
#include <string>

namespace dawn {
using Mask = __uint128_t;
using Move = uint16_t;
using Key = uint64_t;
constexpr char Start[]="lnsgkgsnl/1r5b1/ppppppppp/9/9/9/PPPPPPPPP/1B5R1/LNSGKGSNL b - 1";
enum { Empty, Pawn, Lance, Knight, Silver, Bishop, Rook, Gold, King,
       Tokin, ProLance, ProKnight, ProSilver, Horse, Dragon };
constexpr Mask bit(int i) { return Mask(1)<<i; }
constexpr Mask All=bit(81)-1;
constexpr int None=81;
constexpr int side(int code) {return code>>4;}
constexpr int kind(int code) {return code&15;}
constexpr int rankOf(int c,int sq) {return c?8-sq%9:sq%9;}
constexpr int from(Move m) {return (m>>7)&127;}
constexpr int to(Move m) {return m&127;}
constexpr int promote(Move m) {return (m>>11)&8;}
constexpr int drop(Move m) {return from(m)>=81?from(m)-80:0;}
constexpr Move pack(int f,int t) {return (f<<7)|t;}
constexpr Move Plus=1<<14;
/// 空でない集合から最下位のマス番号を得る。
inline int low(Mask b) {
    return uint64_t(b)?std::countr_zero(uint64_t(b)):64+std::countr_zero(uint64_t(b>>64));
}
/// 空でない集合の最下位のマスを取り除いて返す。
inline int pop(Mask &b) {int i=low(b); b&=b-1; return i;}
/// 盤上の該当マスを数える。
inline int amount(Mask b) {return std::popcount(uint64_t(b))+std::popcount(uint64_t(b>>64));}

/// 1筋から順に各筋を9ビットで表す。81は省略された玉。
struct Board {
    Mask team[2]{}, pieces[15]{}, check{};
    Key key=0;
    uint8_t sq[81]{}, hand[2][8]{};
    int king[2]{None,None}, turn=0, ply=1;
    /// 両軍の駒が占めるマスを返す。
    Mask occupied() const {return team[0]|team[1];}
    /// 金と同じ動きの駒をまとめる。
    Mask golds() const {return pieces[Gold]|pieces[Tokin]|pieces[ProLance]|pieces[ProKnight]|pieces[ProSilver];}
    /// 龍と飛車をまとめる。
    Mask rooks() const {return pieces[Rook]|pieces[Dragon];}
    /// 馬と角をまとめる。
    Mask bishops() const {return pieces[Bishop]|pieces[Horse];}
    /// 着手後の駒種を返す。
    int after(Move m) const {return drop(m)?drop(m):kind(sq[from(m)])+promote(m);}
};

/// 1局面の候補手を保持する。
struct List {
    Move moves[1024];
    int size=0;
    /// 最初の手を指す。
    const Move* begin() const {return moves;}
    /// 最後の手の次を指す。
    const Move* end() const {return moves+size;}
    /// 末尾に1手加える。
    void add(Move m) {moves[size++]=m;}
};

/// 動きが局面に依存しない部分と射線の索引。
struct Geometry {
    Mask step[32][82]{}, ray[8][82]{}, between[82][82]{};
    Mask zone[2]{}, live[2][8]{}, file[9]{};
    Key boardKey[32][81]{}, stockKey[2][8]{};
    /// 座標の差から利きの表と局面識別用の定数を作る。
    Geometry();
};
extern const Geometry geo;

/// 最初の障害物までを残す。垂直は1マス、水平は9マス刻み。
template<int D> inline Mask line(int s, Mask occ) {
    Mask r=geo.ray[D][s], b=r&occ;
    if (!b) return r;
    int q;
    if constexpr (D%2) q=low(b);
    else q=uint64_t(b>>64)?127-std::countl_zero(uint64_t(b>>64)):63-std::countl_zero(uint64_t(b));
    return r^geo.ray[D][q];
}
/// 縦横4方向の最初の遮蔽物までを返す。
inline Mask cross(int s,Mask occ) {
    return line<0>(s,occ)|line<1>(s,occ)|line<2>(s,occ)|line<3>(s,occ);
}
/// 斜め4方向の最初の遮蔽物までを返す。
inline Mask diagonal(int s,Mask occ) {
    return line<4>(s,occ)|line<5>(s,occ)|line<6>(s,occ)|line<7>(s,occ);
}
/// 駒の利きを自駒の占めるマスも含めて求める。
inline Mask reach(int code,int s,Mask occ) {
    Mask a=geo.step[code][s];
    switch(kind(code)) {
        case Lance: return side(code)?line<1>(s,occ):line<0>(s,occ);
        case Bishop: case Horse: return a|diagonal(s,occ);
        case Rook: case Dragon: return a|cross(s,occ);
        default: return a;
    }
}
/// 指定した側からの利きを逆方向に調べる。仮に取り除いた駒は除外する。
inline Mask attackers(const Board &b,int s,int c,Mask occ) {
    const int rev=(1-c)*16;
    Mask threats=(geo.step[rev+Pawn][s]&b.pieces[Pawn]) |
                 (geo.step[rev+Knight][s]&b.pieces[Knight]) |
                 (geo.step[rev+Silver][s]&b.pieces[Silver]) |
                 (geo.step[rev+Gold][s]&b.golds()) |
                 (geo.step[King][s]&(b.pieces[King]|b.pieces[Dragon]|b.pieces[Horse]));
    Mask ours=b.team[c]&occ;
    if (ours&b.rooks()) threats|=cross(s,occ)&b.rooks();
    if (ours&b.bishops()) threats|=diagonal(s,occ)&b.bishops();
    threats|=(c?line<0>(s,occ):line<1>(s,occ))&b.pieces[Lance];
    return threats&ours;
}
/// SFENの4要素を検査し、形式や枚数が不正なら例外を送出する。
Board read(std::string sfen);
/// 移動元を空ける王手と移動先からの王手を安全側に見積もる。
inline bool mayCheck(const Board &b,Move m) {
    int c=b.turn^1,s=b.king[c];
    if (!drop(m)&&((cross(s,0)|diagonal(s,0))&bit(from(m)))) return true;
    return reach(16*c+b.after(m),s,0)&bit(to(m));
}
/// 合法手であることを前提に、元の局面を保って子局面を作る。
Board play(const Board &before,Move m);
/// 王手中は常に全回避手、平時は指定により取りと成りだけを生成する。
void generate(const Board&,List&,bool tactical=false);
/// 局面の合法手からUSI表記で検索し、該当しなければ0を返す。
Move findMove(const Board&,const std::string&);
/// 指し手をUSI表記へ変換する。0は投了とする。
std::string notation(Move);
/// 手番側が入玉宣言の条件を満たすか判定する。
bool declaration(const Board&);
}
