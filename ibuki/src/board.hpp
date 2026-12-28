#pragma once
#include <algorithm>
#include <bit>
#include <cstdint>
#include <stdexcept>
#include <string>

namespace ibuki {
using Bits=__uint128_t;
using U64=uint64_t;
using Move=uint16_t;
enum {P=1,L,N,S,B,R,G,K,Tokin,PL,PN,PS,Horse,Dragon,None=81};
constexpr const char* start="lnsgkgsnl/1r5b1/ppppppppp/9/9/9/PPPPPPPPP/1B5R1/LNSGKGSNL b - 1";
constexpr Bits bit(int s){return Bits(1)<<s;}
constexpr Bits full=bit(81)-1;
constexpr int rank(int s){return s/9;}
constexpr int file(int s){return s%9;}
constexpr int orient(int c,int s){return c?80-s:s;}
constexpr Bits camp(int c){return c?full^(bit(54)-1):bit(27)-1;}
constexpr int src(Move m){return (m>>7)&127;}
constexpr int dst(Move m){return m&127;}
constexpr bool plus(Move m){return m&16384;}
constexpr bool drop(Move m){return src(m)>=81;}
constexpr Move make(int a,int z,bool up=false){return (a<<7)|z|(up<<14);}
inline int count(Bits v){return std::popcount(U64(v))+std::popcount(U64(v>>64));}
inline int first(Bits v){return U64(v)?__builtin_ctzll(U64(v)):64+__builtin_ctzll(U64(v>>64));}
inline int last(Bits v){return v>>64?127-__builtin_clzll(U64(v>>64)):63-__builtin_clzll(U64(v));}
inline int pop(Bits& v){int s=first(v);v&=v-1;return s;}
inline Bits pawns(int c,Bits v){return c?(v<<9)&full:v>>9;}

/// 手番を含む局面。盤の駒番号は先後を含み、集合は駒種と先後で別に持つ。
struct Board{
    Bits side[2],type[15];
    U64 key;
    uint8_t sq[81],hand[2][8],king[2],turn;
    /// 指定地点の色を除いた駒種を返す。
    int at(int s)const{return sq[s]&15;}
    /// 着手後の駒種を求める。
    int placed(Move m)const{return drop(m)?src(m)-81:at(src(m))+8*plus(m);}
    /// 全駒の占有集合を返す。
    Bits occ()const{return side[0]|side[1];}
    /// 金と同様の動きをする駒をまとめる。
    Bits golds()const{return type[G]|type[Tokin]|type[PL]|type[PN]|type[PS];}
};

/// 盤上の全駒と全空きマスへの駒打ちを収める候補手バッファ。
struct Moves{
    Move v[768];
    int n=0;
    /// 生成した先頭手を指す。
    const Move* begin()const{return v;}
    /// 最後の手の直後を指す。
    const Move* end()const{return v+n;}
    /// 末尾へ合法手を登録する。
    void push(Move m){v[n++]=m;}
};

extern Bits step[32][82],ray[8][82],between[82][82],files[9],near[82];
extern U64 salt[32][82];
inline Bits line(int d,int s,Bits occ){
    Bits r=ray[d][s],stop=r&occ;
    return stop?r^ray[d][d<4?first(stop):last(stop)]:r;
}
inline Bits bishop(int s,Bits occ){
    return line(2,s,occ)|line(3,s,occ)|line(6,s,occ)|line(7,s,occ);
}
inline Bits rook(int s,Bits occ){
    return line(0,s,occ)|line(1,s,occ)|line(4,s,occ)|line(5,s,occ);
}
inline Bits reach(int piece,int s,Bits occ){
    int t=piece&15;
    Bits a=step[piece][s];
    if(t==B||t==Horse) a|=bishop(s,occ);
    if(t==R||t==Dragon) a|=rook(s,occ);
    if(t==L) a=line((piece&16)?1:5,s,occ);
    return a;
}
inline Bits attackers(const Board& b,int c,int k,Bits occ){
    int r=16*(c^1);
    Bits a=step[r+P][k]&b.type[P];
    a|=step[r+N][k]&b.type[N];
    a|=step[r+G][k]&b.golds();
    a|=step[r+S][k]&b.type[S];
    a|=step[K][k]&(b.type[K]|b.type[Horse]|b.type[Dragon]);
    Bits diag=b.type[B]|b.type[Horse],orth=b.type[R]|b.type[Dragon];
    if((ray[2][k]|ray[3][k]|ray[6][k]|ray[7][k])&diag&b.side[c])
        a|=bishop(k,occ)&diag;
    if((ray[0][k]|ray[1][k]|ray[4][k]|ray[5][k])&orth&b.side[c])
        a|=rook(k,occ)&orth;
    a|=line(c?5:1,k,occ)&b.type[L];
    return a&b.side[c]&occ;
}
inline Bits checkers(const Board& b){
    return attackers(b,b.turn^1,b.king[b.turn],b.occ());
}
/// 着手後、元局面はそのままで子を返す。入力は合法手に限る。
inline Board play(const Board& p,Move m){
    Board b=p;
    int c=p.turn,z=dst(m),a=src(m),t=p.placed(m),code=16*c+t;
    if(drop(m)){
        --b.hand[c][t];
        b.key-=salt[code][81];
    }else{
        b.type[p.at(a)]^=bit(a);
        b.side[c]^=bit(a);
        b.sq[a]=0;
        b.key-=salt[p.sq[a]][a];
        if(t==K) b.king[c]=z;
    }
    if(int h=p.at(z)){
        ++b.hand[c][h&7];
        b.key+=salt[16*c+(h&7)][81]-salt[p.sq[z]][z];
        b.type[h]^=bit(z);
        b.side[1-c]^=bit(z);
    }
    b.sq[z]=code;
    b.side[c]|=bit(z);
    b.type[t]|=bit(z);
    b.key=(b.key+salt[code][z])^1;
    b.turn^=1;
    return b;
}
Board parse(const std::string& s);
std::string usi(Move m);
Move find(const Board& b,const std::string& m);
bool declare(const Board& b);
void legal(const Board& b,Moves& out,Bits check,bool tactical);
inline void generate(const Board& b,Moves& out,bool tactical=false){
    legal(b,out,checkers(b),tactical);
}
}
