#pragma once
#include <algorithm>
#include <bit>
#include <cstdint>
#include <string>

namespace nagi {
using Mask=__uint128_t;
using Key=uint64_t;
using Move=uint16_t;
using Byte=uint8_t;
enum Kind { P=1,L,N,S,G,B,R,K,Tok,PL,PN,PS,H=14,D };
constexpr int Plus=16384;
constexpr Mask all=(Mask(1)<<81)-1;
constexpr Mask zone[2]={(Mask(1)<<27)-1, all ^ ((Mask(1)<<54)-1)};
constexpr char initial[]="lnsgkgsnl/1r5b1/ppppppppp/9/9/9/PPPPPPPPP/1B5R1/LNSGKGSNL b - 1";
constexpr char glyph[]=" PLNSGBRK";
constexpr Mask bit(int x){return Mask(1)<<x;}
constexpr int from(Move m){return (m>>7)&127;}
constexpr int to(Move m){return m&127;}
constexpr bool drop(Move m){return from(m)>=81;}
constexpr Move move(int x,int y){return (x<<7)|y;}
constexpr Move put(int p,int y){return move(81+p,y);}
constexpr int base(int p){return p==K?K:p&7;}
constexpr int kind(int pc){return pc&15;}
constexpr int rank(int s,int x){return s?8-x/9:x/9;}
inline int low(Mask a){return Key(a)?__builtin_ctzll(Key(a)):64+__builtin_ctzll(Key(a>>64));}
inline int high(Mask a){return Key(a>>64)?127-__builtin_clzll(Key(a>>64)):63-__builtin_clzll(Key(a));}
inline int pull(Mask& a){int x=low(a);a&=a-1;return x;}
inline int count(Mask a){return __builtin_popcountll(Key(a))+__builtin_popcountll(Key(a>>64));}
inline bool multi(Mask m){return m&(m-1);}

/// 9一から段順に並べた駒と色・駒種別集合。種別0には金と金相当をまとめる。
struct Board {
    Mask side[2]{},type[16]{};
    Byte sq[81]{},hand[2][8]{};
    int king[2]{},turn=0,ply=1;
    Key hash=0,pawns=0;
};
/// 合法手の一時領域。再帰ごとに先頭から書き込む。
struct Moves {
    Move m[640];
    int n=0;
};
extern Mask step[2][16][81],ray[82][8],gap[81][81],file[9],canDrop[2][8],ring[81];
extern Key z[32][81],stock[2][8][19];
inline Mask occ(const Board& b){return b.side[0]|b.side[1];}
inline int piece(const Board& b,Move m){return drop(m)?from(m)-81:kind(b.sq[from(m)]);}
inline int after(const Board& b,Move m){return piece(b,m)+((m&Plus)>>11);}
inline Mask lance(int s,int x,Mask o){
    Mask a=ray[x][s],stop=a&o;
    return stop?a^ray[s?low(stop):high(stop)][s]:a;
}
template<int a,int b>
inline Mask axis(int x,Mask o){
    Mask l=ray[x][a],r=ray[x][b],u=l&o,v=r&o;
    return (l|r)^(u?ray[high(u)][a]:0)^(v?ray[low(v)][b]:0);
}
inline Mask rook(int x,Mask o){return axis<0,1>(x,o)|axis<2,3>(x,o);}
inline Mask bishop(int x,Mask o){return axis<4,5>(x,o)|axis<6,7>(x,o);}
inline Mask attacks(int s,int k,int x,Mask o){
    Mask f=step[s][k][x];
    if(k==L) return lance(s,x,o);
    if(k==B||k==H) return f|bishop(x,o);
    if(k==R||k==D) return f|rook(x,o);
    return f;
}
inline Mask threats(const Board& b,int s,int x,Mask o){
    auto t=b.type;
    auto a=step[s^1];
    Mask u=(t[P]&a[P][x])|(t[N]&a[N][x])|(t[S]&a[S][x])|(t[0]&a[G][x])
        |((t[H]|t[D]|t[K])&ring[x]);
    Mask straight=t[R]|t[D]|(t[L]&ray[x][s^1]),diag=t[B]|t[H];
    if(straight&(ray[x][0]|ray[x][1]|ray[x][2]|ray[x][3])) u|=rook(x,o)&straight;
    if(diag&(ray[x][4]|ray[x][5]|ray[x][6]|ray[x][7])) u|=bishop(x,o)&diag;
    return u&b.side[s]&o;
}
inline Mask checkers(const Board& b){return threats(b,b.turn^1,b.king[b.turn],occ(b));}
inline void toggle(Board& b,int pc,int x){
    auto p=kind(pc);
    b.hash^=z[pc][x];
    if(p==P) b.pawns^=z[pc][x];
    b.type[p]^=bit(x);
    b.side[pc>>4]^=bit(x);
    if(p==G||(p>=Tok&&p<=PS)) b.type[0]^=bit(x);
}
inline void pass(Board& b){b.turn^=1;b.hash^=1;b.ply++;}
inline void play(Board& b,Move m){
    int s=b.turn,x=from(m),y=to(m),k;
    if(x>=81){
        k=x-81;
        b.hash^=stock[s][k][--b.hand[s][k]];
    }else{
        int pc=b.sq[x];
        toggle(b,pc,x);
        b.sq[x]=0;
        k=kind(pc)+((m&Plus)>>11);
        if(k==K) b.king[s]=y;
        if(int lost=b.sq[y]){
            int h=base(kind(lost));
            toggle(b,lost,y);
            b.hash^=stock[s][h][b.hand[s][h]++];
        }
    }
    toggle(b,b.sq[y]=k+16*s,y);
    pass(b);
}
Mask blockers(const Board& b,int kingSide);
void generate(const Board& b,Moves& list,Mask checks,bool tactical=false,bool compact=false);
inline void generate(const Board& b,Moves& list){generate(b,list,checkers(b));}
bool declareWin(const Board&);
Board parse(const std::string& sfen);
std::string usi(Move);
Move legal(const Board&,const std::string&);
}
