#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <stdexcept>
#include <bit>
#include <random>

namespace tk {
using namespace std;
using U=uint64_t;
using Bits=__uint128_t;
using Move=uint16_t;
enum Kind { Empty,P,L,N,S,G,B,R,K,PP,PL,PN,PS,H=14,D };
constexpr int Black=0,White=1;
constexpr Bits all=(Bits(1)<<81)-1;
constexpr auto initial="lnsgkgsnl/1r5b1/ppppppppp/9/9/9/PPPPPPPPP/1B5R1/LNSGKGSNL b - 1";
constexpr auto letters=".PLNSGBRK";
constexpr Bits bit(int i){return Bits(1)<<i;}
inline int first(Bits a){return U(a)?__builtin_ctzll(a):64+__builtin_ctzll(a>>64);}
inline int pop(Bits& a){int t=first(a);a&=a-1;return t;}
inline int last(Bits a){return (a>>64)?127-__builtin_clzll(a>>64):63-__builtin_clzll(a);}
inline int count(Bits a){return popcount(U(a))+popcount(U(a>>64));}
inline int kind(int x){return x&15;}
inline int raw(int x){return x&7;}
inline int side(int x){return x>>4;}
inline int man(int c,int k){return 16*c+k;}
inline int file(int t){return t%9;}
inline int row(int t){return t/9;}
inline int orient(int t,int c){return c?80-t:t;}
inline int advance(int c){return c?9:-9;}
inline int to(Move m){return m&127;}
inline int src(Move m){return (m>>7)&127;}
inline int pro(Move m){return m>>14;}
inline bool drop(Move m){return src(m)>80;}
inline Move act(int s,int t,int u=0){return (u<<14)|(s<<7)|t;}
inline Move put(int k,int t){return act(80+k,t);}
inline string square(int t){return string{char('9'-file(t)),char('a'+row(t))};}
inline string notation(Move a){
    if(!a)return "resign";
    return (drop(a)?string{letters[src(a)-80],'*'}:square(src(a)))+square(to(a))+(pro(a)?"+":"");
}

inline Bits beam[82][8],between[81][81],step[32][81],zone[2],dead[32],columns[9],wide[81];
inline uint8_t dist[81][81];
inline U salt[32][81],stock[2][8][20],turnKey;
inline void init(){
    mt19937_64 rand(4059776);
    turnKey=rand();
    for(auto& a:salt)for(auto& b:a)b=rand();
    for(auto& a:stock)for(auto& b:a)for(auto& u:b)u=rand();
    for(int i=0;i<81;i++){
        columns[file(i)]|=bit(i);
        for(int c:{0,1}){
            int y=row(orient(i,c));
            if(y<3)zone[c]|=bit(i);
            if(!y)dead[man(c,P)]|=bit(i),dead[man(c,L)]|=bit(i);
            if(y<2)dead[man(c,N)]|=bit(i);
        }
        for(int d=0;d<8;d++){
            constexpr int dx[]={0,0,-1,1,-1,1,1,-1},dy[]={-1,1,0,0,-1,1,-1,1};
            int x=file(i),y=row(i);
            while(true){
                x+=dx[d];y+=dy[d];if(unsigned(x)>=9||unsigned(y)>=9)break;
                int j=9*y+x;between[i][j]=beam[i][d];beam[i][d]|=bit(j);
            }
        }
        for(int j=0;j<81;j++)if(j!=i){
            int x=abs(file(i)-file(j)),y=row(i)-row(j);
            int r=dist[i][j]=max(x,abs(y));
            if(r<=2)wide[i]|=bit(j);
            for(int c:{0,1}){
                int f=c?-y:y;
                if(f==1&&x==0)step[man(c,P)][i]|=bit(j);
                if(f==2&&x==1)step[man(c,N)][i]|=bit(j);
                if(r!=1)continue;
                if(f==1||(x==1&&f==-1))step[man(c,S)][i]|=bit(j);
                if(f>=0||x==0)for(int k:{G,PP,PL,PN,PS})step[man(c,k)][i]|=bit(j);
                for(int k:{K,H,D})step[man(c,k)][i]|=bit(j);
            }
        }
    }
}
template<int dir> inline Bits ray(int s,Bits full){
    Bits path=beam[s][dir],hits=path&full;
    if(!hits)return path;
    int end=(dir&1)?first(hits):last(hits);
    return path^beam[end][dir];
}
inline Bits straight(int s,Bits o){return ray<0>(s,o)|ray<1>(s,o)|ray<2>(s,o)|ray<3>(s,o);}
inline Bits diagonal(int s,Bits o){return ray<4>(s,o)|ray<5>(s,o)|ray<6>(s,o)|ray<7>(s,o);}
inline Bits spear(int s,int c,Bits o){return c?ray<1>(s,o):ray<0>(s,o);}
inline Bits cover(int u,int s,Bits o){
    Bits hits=step[u][s];
    switch(kind(u)){
        case L:return spear(s,side(u),o);
        case B:case H:return diagonal(s,o)|hits;
        case R:case D:return straight(s,o)|hits;
        default:return hits;
    }
}
/// 盤と持駒を値として保持し、占有集合と二種類の局面鍵も一緒に更新する。
struct Board{
    Bits army[2],pawns,knights,silvers,golds,near,bishops,rooks,lances;
    U hash,shape;
    uint8_t a[81],hand[2][8],king[2],us;
};
inline Bits occupied(const Board& b){return b.army[0]|b.army[1];}
inline void toggle(Board& b,int u,int t){
    Bits z=bit(t);
    b.hash^=salt[u][t];
    b.army[side(u)]^=z;
    switch(kind(u)){
        case P:b.pawns^=z;b.shape^=salt[u][t];break;
        case L:b.lances^=z;break;
        case N:b.knights^=z;break;
        case S:b.silvers^=z;break;
        case K:b.king[side(u)]=t;b.near^=z;break;
        case H:b.near^=z;[[fallthrough]];
        case B:b.bishops^=z;break;
        case D:b.near^=z;[[fallthrough]];
        case R:b.rooks^=z;break;
        default:b.golds^=z;
    }
}
inline Board read(const string& sfen){
    auto fail=[](){throw invalid_argument("SFEN");};
    istringstream in(sfen);
    string pos,turn,hand,tail;int num=0;
    if(!(in>>pos>>turn>>hand>>num)||num<1||in>>tail)fail();
    if(turn!="b"&&turn!="w")fail();
    Board b{};
    b.us=turn=="w";if(b.us)b.hash=turnKey;
    auto piece=[&](char ch){
        const char* p=strchr(letters,toupper((unsigned char)ch));
        if(!p||p==letters||!*p)fail();
        return man(islower((unsigned char)ch)!=0,int(p-letters));
    };
    int n=0,x=0,r=0,kings[2]{},available[]={0,18,4,4,4,4,2,2,2};
    bool up=false;
    for(char ch:pos){
        if(ch=='/'&&!up){if(x!=9||++r>8)fail();x=0;continue;}
        if(ch=='+'&&!up){up=true;continue;}
        if(ch>='1'&&ch<='9'&&!up){x+=ch-'0';if(x>9)fail();continue;}
        int u=piece(ch),k=kind(u);
        if(x>=9||--available[k]<0||(up&&(k==G||k==K)))fail();
        if(k==K)kings[side(u)]++;
        int t=r*9+x++;
        b.a[t]=u+8*up;up=false;toggle(b,b.a[t],t);
    }
    if(x!=9||r!=8||up||kings[0]!=1||kings[1]!=1)fail();
    if(hand!="-")for(char ch:hand){
        if(ch>='0'&&ch<='9'){
            n=10*n+ch-'0';if(n<1||n>18)fail();continue;
        }
        int u=piece(ch),c=side(u),k=kind(u),cnt=max(1,n);n=0;
        if(k==K||(available[k]-=cnt)<0)fail();
        while(cnt--)b.hash^=stock[c][k][b.hand[c][k]++];
    }
    if(n)fail();
    return b;
}
inline int arrival(const Board& b,Move m){
    return drop(m)?man(b.us,src(m)-80):b.a[src(m)]+8*pro(m);
}
inline void flip(Board& b){b.us^=1;b.hash^=turnKey;}
inline Board play(const Board& b,Move m){
    Board p=b;int c=b.us,t=to(m),s=src(m),u=arrival(b,m);
    if(s>80){
        int k=s-80;
        p.hash^=stock[c][k][--p.hand[c][k]];
    }else{
        toggle(p,p.a[s],s);p.a[s]=0;
        if(int v=p.a[t]){
            int k=raw(v);
            toggle(p,v,t);p.hash^=stock[c][k][p.hand[c][k]++];
        }
    }
    toggle(p,u,t);p.a[t]=u;flip(p);return p;
}
inline Bits attackers(const Board& p,int t,int c,Bits o){
    auto* s=step+16*(c^1);
    Bits feet=(s[P][t]&p.pawns)|(s[N][t]&p.knights)|(s[S][t]&p.silvers)
              |(s[G][t]&p.golds)|(s[K][t]&p.near);
    Bits r=straight(t,o)&p.rooks;
    Bits b=diagonal(t,o)&p.bishops;
    Bits l=spear(t,c^1,o)&p.lances;
    return (r|b|l|feet)&p.army[c]&o;
}
inline Bits checks(const Board& b){return attackers(b,b.king[b.us],1-b.us,occupied(b));}
inline bool win(const Board& b){
    int c=b.us;
    if(!(bit(b.king[c])&zone[c])||checks(b))return false;
    Bits group=zone[c]&b.army[c];
    int n=count(group)-1;
    if(n<10)return false;
    int points=n+4*count(group&(b.rooks|b.bishops));
    for(int k=1;k<=7;k++)points+=b.hand[c][k]*(k>=6?5:1);
    return points>=28-c;
}
/// 盤上の合法手を格納する固定長リスト。
struct Moves{Move m[640];int n=0;};
inline bool tactical(const Board& b,Move m){return pro(m)||b.a[to(m)];}
inline Bits shields(const Board& b,int t,int c){
    Bits lines=((beam[t][0]|beam[t][1]|beam[t][2]|beam[t][3])&b.rooks)
              |((beam[t][4]|beam[t][5]|beam[t][6]|beam[t][7])&b.bishops)
              |(beam[t][c]&b.lances);
    lines&=b.army[1-c];
    Bits mask=0;
    while(lines){
        Bits blocked=between[t][pop(lines)]&occupied(b);
        if(blocked&&!(blocked&(blocked-1)))mask|=blocked;
    }
    return mask;
}
inline void generate(const Board& b,Moves& out,bool noisy=false,bool trim=false,bool single=false){
    int c=b.us,e=c^1,t=b.king[c];
    Bits own=b.army[c],o=occupied(b),them=b.army[e]&~bit(b.king[e]);
    Bits threats=attackers(b,t,e,o);
    noisy&=!threats;
    Bits allowed=all&~own&~bit(b.king[e]);
    Bits king=step[K][t]&allowed;
    if(noisy)king&=them;
    while(king){
        int j=pop(king);
        if(!attackers(b,j,e,o^bit(t))){
            out.m[out.n++]=act(t,j);
            if(single)return;
        }
    }
    if(threats){
        if(threats&(threats-1))return;
        allowed&=threats|between[t][first(threats)];
    }
    Bits pinned=shields(b,t,c),pieces=own^bit(t);
    while(pieces){
        int i=pop(pieces),u=b.a[i],k=kind(u);
        Bits dest=cover(u,i,o)&allowed;
        bool can=k<K&&k!=G;
        Bits promo=can?((zone[c]&bit(i))?all:zone[c]):0;
        if(noisy)dest&=them|promo;
        while(dest){
            int j=pop(dest);
            if(pinned&bit(i)){
                // 移動先で射線を塞ぐ場合と、王手駒を取る場合を区別する。
                if(attackers(b,t,e,(o^bit(i))|bit(j))&~bit(j))continue;
            }
            if(promo&bit(j)){
                out.m[out.n++]=act(i,j,1);
                if(single)return;
                if((dead[u]&bit(j))||(trim&&!threats&&(k==P||k==B||k==R))||(noisy&&!(them&bit(j))))continue;
            }
            out.m[out.n++]=act(i,j);
            if(single)return;
        }
    }
    if(noisy)return;
    Bits empty=allowed&~o;
    if(!empty)return;
    for(int k=1;k<=7;k++)if(b.hand[c][k]){
        Bits dest=empty&~dead[man(c,k)];
        if(k==P){
            Bits pawns=b.pawns&own;
            while(pawns)dest&=~columns[file(pop(pawns))];
        }
        while(dest){
            int j=pop(dest);Move m=put(k,j);
            if(k==P&&(step[man(c,P)][j]&bit(b.king[e]))){
                Moves answer;
                generate(play(b,m),answer,false,false,true);
                if(!answer.n)continue;
            }
            out.m[out.n++]=m;
            if(single)return;
        }
    }
}
inline Move parse(const Board& b,const string& word){
    Moves a;generate(b,a);
    for(int i=0;i<a.n;i++)if(notation(a.m[i])==word)return a.m[i];
    return 0;
}
}
