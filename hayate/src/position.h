#pragma once
#include <bit>
#include <cstdint>
#include <string>
#include <string_view>

namespace hayate {
using Set=__uint128_t;
using Move=uint16_t;
constexpr int None=81;
constexpr Set one(int s){return Set(1)<<s;}
constexpr Set Full=one(81)-1;
constexpr int count(Set s){return std::popcount(uint64_t(s))+std::popcount(uint64_t(s>>64));}
inline int first(Set s){
    return uint64_t(s)?std::countr_zero(uint64_t(s)):64+std::countr_zero(uint64_t(s>>64));
}
inline int take(Set& s){int i=first(s);s&=s-1;return i;}
constexpr int view(int s,int side){return side?80-s:s;}
constexpr Set Camp[2]={one(27)-1,Full&(Full<<54)};
enum Piece {P=1,L,N,S,G,B,R,K,PP,PL,PN,PS,H=14,D};
constexpr int type(int pc){return pc&15;}
constexpr int base(int pc){return type(pc)>K?pc&7:type(pc);}
constexpr int color(int pc){return pc>>4;}
constexpr int man(int t,int side){return t+(side<<4);}
constexpr int from(Move m){return (m>>7)&127;}
constexpr int to(Move m){return m&127;}
constexpr bool up(Move m){return m&0x4000;}
constexpr bool drop(Move m){return from(m)>80;}
constexpr Move move(int a,int b,bool promote=false){return (a<<7)+b+(promote<<14);}
constexpr std::string_view Start="lnsgkgsnl/1r5b1/ppppppppp/9/9/9/PPPPPPPPP/1B5R1/LNSGKGSNL b - 1";

/// 1aから9iまで段ごとに並べる。先手0、後手1。駒の第4ビットは後手の印。
struct Position {
    Set units[16]{},side[2]{};
    uint64_t id=0;
    uint8_t cell[81]{},hand[2][8]{},king[2]{None,None};
    int turn=0;
    /// 両軍の駒がある場所を返す。
    Set occ() const {return side[0]|side[1];}
    /// 指定側の駒種に絞り込む。
    Set pieces(int c,int t) const {return side[c]&units[t];}
    /// 着手前の駒種を返す。打つ駒の移動元は80に駒種を加えた値。
    int mover(Move m) const {return drop(m)?from(m)-80:type(cell[from(m)]);}
};

/// 生成器が書き込む合法手の配列。終端は含まない。
struct Moves {
    Move data[768];
    int n=0;
    /// 先頭位置を返す。
    const Move* begin() const {return data;}
    /// 終端位置を返す。
    const Move* end() const {return data+n;}
    /// 同一の成り指定を含む指し手の有無を返す。
    bool contains(Move m) const;
};

enum Mode {All,Checks,Tactics};
bool parse(Position& p,std::string_view text);
std::string sfen(const Position& p);
std::string name(Move m);
Move findMove(const Position& p,std::string_view text);
void play(Position& p,Move m);
Set attack(int pc,int s,Set occ);
Set attackers(const Position& p,int square,int side,Set occ);
inline bool threatened(const Position& p,int side){
    return attackers(p,p.king[side],side^1,p.occ())!=0;
}
inline bool inCheck(const Position& p){return threatened(p,p.turn);}
inline Set checkers(const Position& p){return attackers(p,p.king[p.turn],p.turn^1,p.occ());}
/// 同じ局面で計算した王手駒集合を再利用する。
void generateKnown(const Position& p,Moves& out,Mode mode,Set checks);
inline void generate(const Position& p,Moves& out,Mode mode=All){
    generateKnown(p,out,mode,checkers(p));
}
bool declareWin(const Position& p);
}
