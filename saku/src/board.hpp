#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <cctype>
#include <stdexcept>
#include <sstream>
#include <iostream>
#include <vector>
#include <string_view>

namespace sa {
using U=uint64_t;
using Bits=unsigned __int128;
using Move=uint16_t;
enum Kind {P=1,L,N,S,G,B,R,K,Tokin=9,Uma=14,Ryu=15};
constexpr std::string_view symbol=".PLNSGBRK";
constexpr auto flat="lnsgkgsnl/1r5b1/ppppppppp/9/9/9/PPPPPPPPP/1B5R1/LNSGKGSNL b - 1";
constexpr Bits bit(int s){return Bits(1)<<s;}
constexpr Bits full=bit(81)-1;
inline int len(Bits q){return std::popcount(U(q))+std::popcount(U(q>>64));}
inline bool many(Bits q){return (q&(q-1))!=0;}
inline int low(Bits q){return U(q)?std::countr_zero(U(q)):64+std::countr_zero(U(q>>64));}
inline int high(Bits q){return U(q>>64)?127-std::countl_zero(U(q>>64)):63-std::countl_zero(U(q));}
inline int next(Bits& q){int x=low(q);q&=q-1;return x;}
constexpr int pc(int type,int color){return type*2+color;}
constexpr int type(int man){return man>>1;}
constexpr bool promoteOK(int k){return k>=1&&k<K&&k!=G;}
constexpr int file(int s){return s/9;}
constexpr int rank(int s){return s%9;}
constexpr int home(int x,int color){return color?80-x:x;}
constexpr int dest(Move m){return m&127;}
constexpr int src(Move m){return (m>>7)&127;}
constexpr bool drop(Move m){return src(m)>=81;}
constexpr bool up(Move m){return m&16384;}
constexpr Move make(int from,int to,bool promote=false){return Move((from<<7)+to+(promote<<14));}
inline Bits step[32][81],ray[81][8],bridge[81][81],lane[512],legal[2][9],zone[2],disk[81];
inline uint8_t dist[81][81];
inline U boardKeys[81][32],handKeys[16][19];
inline void initBoard(){
    U z=0xb89d76a5413328cfULL;
    auto key=[&](){
        z^=z>>12;z^=z<<25;z^=z>>27;
        return (z*2685821657736338717ULL)&~U(1);
    };
    for(auto& row:boardKeys)for(auto& n:row)n=key();
    for(auto& row:handKeys)for(auto& n:row)n=key();
    constexpr int vectors[8][2]={{0,-1},{0,1},{-1,0},{1,0},{-1,-1},{1,1},{-1,1},{1,-1}};
    for(int i=0;i<81;i++){
        for(int d=0;d<8;d++){
            int x=file(i),y=rank(i);
            for(;;){
                x+=vectors[d][0];y+=vectors[d][1];
                if(unsigned(x)>8||unsigned(y)>8)break;
                int j=x*9+y;
                bridge[i][j]=ray[i][d];
                ray[i][d]|=bit(j);
            }
        }
        for(int mask=0;mask<512;mask++)if((mask&(1<<file(i)))==0)lane[mask]|=bit(i);
        for(int c:{0,1}){
            int relative=rank(home(i,c));
            if(relative<3)zone[c]|=bit(i);
            for(int k=P;k<=K;k++)if(relative>=(k==N?2:int(k<=L)))legal[c][k]|=bit(i);
            for(int j=0;j<81;j++){
                int x=abs(file(i)-file(j)),y=rank(home(i,c))-rank(home(j,c));
                int r=std::max(x,abs(y));
                dist[i][j]=r;
                if(r<=2)disk[i]|=bit(j);
                if(x==1&&y==2)step[pc(N,c)][i]|=bit(j);
                if(r!=1)continue;
                for(int k:{K,Uma,Ryu})step[pc(k,c)][i]|=bit(j);
                if(y==1&&!x)step[pc(P,c)][i]|=bit(j);
                if(y==1||(y==-1&&x))step[pc(S,c)][i]|=bit(j);
                if(y>=0||!x)step[pc(G,c)][i]|=bit(j);
            }
            for(int k=9;k<=12;k++)step[pc(k,c)][i]=step[pc(G,c)][i];
        }
    }
}
template<int d> inline Bits slide(int from,Bits all){
    Bits line=ray[from][d];
    Bits stop=line&all;
    if(!stop)return line;
    int fence=(d&1)?low(stop):high(stop);
    return line&~ray[fence][d];
}
inline Bits cross(int i,Bits q){
    return slide<0>(i,q)|slide<1>(i,q)|slide<2>(i,q)|slide<3>(i,q);
}
inline Bits diag(int i,Bits q){
    return slide<4>(i,q)|slide<5>(i,q)|slide<6>(i,q)|slide<7>(i,q);
}
inline Bits reach(int man,int i,Bits all){
    Bits a=step[man][i];
    switch(type(man)){
    case L:return man&1?slide<1>(i,all):slide<0>(i,all);
    case Uma:case B:return diag(i,all)|a;
    case Ryu:case R:return cross(i,all)|a;
    default:return a;
    }
}
/// 筋ごとに9ビットを割り当て、駒種と色を別の集合で管理する。
struct Board {
    Bits occupancy[2],kind[9];
    U id,form;
    uint8_t sq[81],held[16],king[2];
    uint16_t files[2];
    int turn;
};
inline Bits all(const Board& b){return b.occupancy[0]|b.occupancy[1];}
inline int arrival(const Board& b,Move m){
    return drop(m)?src(m)-80:type(b.sq[src(m)])+8*up(m);
}
inline void flip(Board& b,int x,int man){
    int k=type(man),c=man&1;
    b.id^=boardKeys[x][man];
    b.occupancy[c]^=bit(x);
    if(k==P){
        b.files[c]^=1<<file(x);
        b.form^=boardKeys[x][man];
    }
    if(k==K)b.king[c]=x;
    if(k>=Uma)b.kind[K]^=bit(x);
    b.kind[k>=Uma?k-8:k>K?G:k]^=bit(x);
}
inline Board moved(const Board& b,Move a){
    Board v=b;
    int t=dest(a),u=src(a),c=b.turn;
    if(drop(a)){
        int hand=pc(u-80,c);
        v.id^=handKeys[hand][v.held[hand]--];
    }else{
        flip(v,u,b.sq[u]);v.sq[u]=0;
        if(b.sq[t]){
            int hand=pc(type(b.sq[t])&7,c);
            flip(v,t,b.sq[t]);
            v.id^=handKeys[hand][++v.held[hand]];
        }
    }
    v.sq[t]=pc(arrival(b,a),c);
    flip(v,t,v.sq[t]);
    v.turn^=1;v.id^=1;
    return v;
}
inline Bits attacks(const Board& b,int x,int by,Bits busy){
    Bits team=b.occupancy[by]&busy;
    auto a=b.kind;
    int reverse=1-by;
    Bits find=(a[P]&step[pc(P,reverse)][x])|(a[N]&step[pc(N,reverse)][x])
        |(a[S]&step[pc(S,reverse)][x])|(a[G]&step[pc(G,reverse)][x])|(a[K]&step[pc(K,0)][x]);
    if(team&a[B])find|=diag(x,busy)&a[B];
    if(team&a[R])find|=cross(x,busy)&a[R];
    if(team&a[L])find|=(by?slide<0>(x,busy):slide<1>(x,busy))&a[L];
    return find&team;
}
inline Bits check(const Board& b){return attacks(b,b.king[b.turn],b.turn^1,all(b));}
inline Bits shield(const Board& b,int c){
    int x=b.king[c];
    Bits snipers=(cross(x,0)&b.kind[R])|(diag(x,0)&b.kind[B])|(ray[x][c]&b.kind[L]);
    snipers&=b.occupancy[1-c];
    Bits singles=0;
    while(snipers){
        Bits blockers=bridge[x][next(snipers)]&all(b);
        if(!many(blockers))singles|=blockers;
    }
    return singles;
}
inline bool declare(const Board& b){
    int c=b.turn;
    Bits camp=b.occupancy[c]&zone[c];
    if(!(camp&bit(b.king[c]))||len(camp)<11||check(b))return false;
    int total=len(camp)-1+4*len(camp&(b.kind[B]|b.kind[R]));
    for(int k=P;k<K;k++)total+=(k>=B?5:1)*b.held[pc(k,c)];
    return total>=28-c;
}
/// 候補のバッファ。最大駒数と成り不成、打ちを含めて保持する。
struct Batch{Move m[640];int n;};
inline void generate(const Board& b,Batch& a,bool force=false,bool narrow=false,Bits checking=~Bits(0)){
    a.n=0;
    int c=b.turn,d=1-c,x=b.king[c];
    Bits busy=all(b),own=b.occupancy[c],opp=b.occupancy[d];
    Bits permitted=full&~(own|bit(b.king[d]));
    if(checking==~Bits(0))checking=check(b);
    if(checking)force=narrow=false;
    Bits steps=step[pc(K,c)][x]&permitted;
    if(force)steps&=opp;
    while(steps){
        int y=next(steps);
        if(!attacks(b,y,d,busy^bit(x)))a.m[a.n++]=make(x,y);
    }
    if(many(checking))return;
    if(checking)permitted&=checking|bridge[x][low(checking)];
    Bits bound=shield(b,c);
    Bits pawns=b.kind[P]&own&~bound;
    Bits pp=(c?pawns<<1:pawns>>1)&permitted;
    Bits promotions=pp&zone[c];
    if(narrow)pp^=promotions;
    if(force)pp&=opp;
    pp&=legal[c][P];
    int back=1-2*c;
    while(promotions){
        int y=next(promotions);
        a.m[a.n++]=make(y+back,y,true);
    }
    while(pp){
        int y=next(pp);
        a.m[a.n++]=make(y+back,y);
    }
    Bits others=own&~(pawns|bit(x));
    while(others){
        int from=next(others),k=type(b.sq[from]);
        Bits dests=reach(b.sq[from],from,busy)&permitted;
        Bits option=promoteOK(k)?((zone[c]&bit(from))?full:zone[c]):0;
        if(force)dests&=opp|option;
        while(dests){
            int to=next(dests);
            if(bound&bit(from)){
                Bits changed=(busy^bit(from))|bit(to);
                if(attacks(b,x,d,changed)&~bit(to))continue;
            }
            if(bit(to)&option){
                a.m[a.n++]=make(from,to,true);
                if(narrow&&(k==P||k>=B))continue;
                if(!(legal[c][k]&bit(to)))continue;
            }
            if(!force||b.sq[to])a.m[a.n++]=make(from,to);
        }
    }
    if(force)return;
    Bits empty=permitted&~busy;
    for(int k=P;k<K;k++){
        if(!b.held[pc(k,c)])continue;
        Bits points=empty&legal[c][k];
        if(k==P){
            points&=lane[b.files[c]];
            Bits head=points&step[pc(P,d)][b.king[d]];
            if(head){
                Batch def;
                generate(moved(b,make(81,low(head))),def);
                if(def.n==0)points^=head;
            }
        }
        while(points)a.m[a.n++]=make(80+k,next(points));
    }
}
inline std::string label(int s){return {char(file(s)+'1'),char(rank(s)+'a')};}
inline std::string usi(Move m){
    if(!m)return "resign";
    auto lead=drop(m)?std::string{symbol[src(m)-80],'*'}:label(src(m));
    return lead+label(dest(m))+(up(m)?"+":"");
}
inline Move lookup(const Board& b,std::string_view word){
    if(word.size()!=4&&(word.size()!=5||word[4]!='+'))return 0;
    auto cell=[&](int i){
        int f=word[i]-'1',r=word[i+1]-'a';
        return unsigned(f)<9&&unsigned(r)<9?f*9+r:-1;
    };
    int i=cell(0),j=cell(2);
    auto v=symbol.find(word[0]);
    if(word[1]=='*'&&v>0&&v<K&&word.size()==4)i=int(v)+80;
    if(i<0||j<0)return 0;
    auto candidate=make(i,j,word.size()==5);
    Batch a;generate(b,a);
    for(int t=0;t<a.n;t++)if(a.m[t]==candidate)return candidate;
    return 0;
}
inline Board load(const std::string& sfen){
    Board b{};
    std::istringstream in(sfen);
    std::string pieces,side,hand,rest;
    int ply;
    auto want=[](bool ok){if(!ok)throw std::invalid_argument("invalid SFEN");};
    want(bool(in>>pieces>>side>>hand>>ply)&&ply>0&&!(in>>rest));
    want(side=="b"||side=="w");b.turn=b.id=side=="w";
    int available[]={0,18,4,4,4,4,2,2,2};
    bool kings[2]={};
    int f=8,r=0;
    bool raised=false;
    auto parse=[&](unsigned char ch){
        auto k=symbol.find(std::toupper(ch));
        want(k>=P&&k<=K);
        return int(k);
    };
    for(char ch:pieces){
        if(ch=='/'){want(!raised&&f==-1&&r<8);r++;f=8;continue;}
        if(ch=='+'){want(!raised);raised=true;continue;}
        if(ch>='1'&&ch<='9'){f-=ch-'0';want(!raised&&f>=-1);continue;}
        int k=parse(ch),c=ch>='a',i=9*f+r;
        want(f>=0&&--available[k]>=0);
        if(raised)want(promoteOK(k));
        else{
            want(legal[c][k]&bit(i));
            if(k==K){want(!kings[c]);kings[c]=true;}
            if(k==P)want(!(b.files[c]&(1<<f)));
        }
        b.sq[i]=pc(k+8*raised,c);flip(b,i,b.sq[i]);
        --f;raised=false;
    }
    want(kings[0]&&kings[1]&&!raised&&f==-1&&r==8);
    int n=0;
    if(hand!="-")for(char ch:hand){
        if(ch>='0'&&ch<='9'){
            n=10*n+ch-'0';want(n>0&&n<=18);continue;
        }
        int k=parse(ch),p=pc(k,ch>='a');
        n=std::max(n,1);
        want(k<K&&!b.held[p]&&available[k]>=n);
        available[k]-=n;b.held[p]=n;
        for(int j=1;j<=n;j++)b.id^=handKeys[p][j];
        n=0;
    }
    want(!n&&!attacks(b,b.king[1-b.turn],b.turn,all(b)));
    return b;
}
}
