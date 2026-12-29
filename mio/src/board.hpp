#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace mio {
using Bits=__uint128_t;
using U=uint64_t;
using Move=uint16_t;
enum {P=1,L,N,S,G,B,R,K,T=9,H=14,D=15};
inline constexpr char glyph[]=".PLNSGBRK";
inline constexpr char initial[]="lnsgkgsnl/1r5b1/ppppppppp/9/9/9/PPPPPPPPP/1B5R1/LNSGKGSNL b - 1";
inline Bits bit(int i){return Bits(1)<<i;}
inline const Bits full=bit(81)-1;
inline int low(Bits b){return U(b)?std::countr_zero(U(b)):64+std::countr_zero(U(b>>64));}
inline int high(Bits b){return b>>64?127-std::countl_zero(U(b>>64)):63-std::countl_zero(U(b));}
inline int pop(Bits& b){int s=low(b);b&=b-1;return s;}
inline int num(Bits b){return std::popcount(U(b))+std::popcount(U(b>>64));}
inline bool many(Bits b){return b&(b-1);}
inline int raw(int k){return k==K?K:k&7;}
inline int dst(Move m){return m&127;}
inline int src(Move m){return (m>>7)&127;}
inline bool up(Move m){return m>>14;}
inline bool drop(Move m){return src(m)>80;}
inline Move make(int i,int j,bool pro=false){return (i<<7)|j|(pro<<14);}
inline int rank(int c,int i){return c?8-i%9:i%9;}
inline int rel(int c,int i){return c?80-i:i;}
inline Bits lane(int f){return Bits(511)<<(9*f);}
inline Bits line[82][8],between[81][81],step[32][81],zone[2],allow[2][8],fileFilter[512];
inline U z[32][81],pocket[2][8][19];
inline uint8_t dist[81][81];
inline int delta[8]={-1,1,-9,9,-10,10,-8,8};

/// 1一を0とし、筋の中を連続配置する。飛び越しを除いた射線を作る。
inline void init(){
    U rng=3257681;
    auto rand64=[&](){rng^=rng<<13;rng^=rng>>7;rng^=rng<<17;return rng&~U(1);};
    for(auto& t:z)for(auto& x:t)x=rand64();
    for(auto& side:pocket)for(auto& t:side)for(auto& x:t)x=rand64();
    for(int f=0;f<512;f++)for(int i=0;i<9;i++)if(!(f>>i&1))fileFilter[f]|=lane(i);
    for(int i=0;i<81;i++){
        for(int j=0;j<81;j++)
            dist[i][j]=std::max(abs(i%9-j%9),abs(i/9-j/9));
        for(int d=0;d<8;d++){
            int v=delta[d];
            for(int j=i+v;j>=0&&j<81&&dist[i][j]==abs((j-i)/v);j+=v){
                between[i][j]=line[i][d];
                line[i][d]|=bit(j);
            }
        }
        for(int c:{0,1}){
            if(rank(c,i)<3)zone[c]|=bit(i);
            for(int k=P;k<=R;k++)
                if(rank(c,i)>=(k==N?2:k<=L?1:0))allow[c][k]|=bit(i);
            auto a=step+c*16;
            for(int j=0;j<81;j++)if(i!=j){
                int x=abs(j/9-i/9), y=rank(c,i)-rank(c,j);
                if(x==1&&y==2)a[N][i]|=bit(j);
                if(dist[i][j]>1)continue;
                a[K][i]|=bit(j);
                if(!x&&y==1)a[P][i]|=bit(j);
                if(y==1||(x&&y==-1))a[S][i]|=bit(j);
                if(!x||y>=0)a[G][i]|=bit(j);
            }
            for(int k=T;k<=12;k++)a[k][i]=a[G][i];
            a[D][i]=a[H][i]=a[K][i];
        }
    }
}
template<int d> inline Bits ray(int i,Bits occ){
    Bits a=line[i][d], b=a&occ;
    return b?a^line[(d%2)?low(b):high(b)][d]:a;
}
inline Bits cross(int i,Bits o){return ray<0>(i,o)|ray<1>(i,o)|ray<2>(i,o)|ray<3>(i,o);}
inline Bits diag(int i,Bits o){return ray<4>(i,o)|ray<5>(i,o)|ray<6>(i,o)|ray<7>(i,o);}
inline Bits lance(int c,int i,Bits o){return c?ray<1>(i,o):ray<0>(i,o);}
inline Bits attack(int u,int i,Bits o){
    int k=u&15;
    Bits a=step[u][i];
    if(k==L)return lance(u>>4,i,o);
    if(k==B||k==H)return a|diag(i,o);
    if(k==R||k==D)return a|cross(i,o);
    return a;
}

/// 局面は値型。types は成小駒を金に集約し、盤上配列は元の種類を維持する。
struct Pos{
    Bits own[2],types[16];
    U key,pawns;
    uint8_t cell[81],hand[2][8],king[2],turn;
    uint16_t files[2];
};
inline Bits occ(const Pos& p){return p.own[0]|p.own[1];}
inline int kind(const Pos& p,Move m){return drop(m)?src(m)-81:(p.cell[src(m)]&15)+(up(m)?8:0);}
inline void toggle(Pos& p,int s,int u){
    int k=u&15,c=u>>4;
    p.key^=z[u][s];p.own[c]^=bit(s);
    p.types[k>=9&&k<=12?G:k]^=bit(s);
    if(k==P){p.files[c]^=1<<(s/9);p.pawns^=z[u][s];}
    if(k==K)p.king[c]=s;
}
inline Pos next(const Pos& p,Move m){
    Pos q=p;
    int c=p.turn,i=src(m),j=dst(m),u;
    if(i>80){
        int k=i-81;
        q.key^=pocket[c][k][--q.hand[c][k]];
        u=k+c*16;
    }else{
        u=q.cell[i]; toggle(q,i,u);q.cell[i]=0;
        if(up(m))u+=8;
        if(int v=q.cell[j]){
            int k=v&7;
            toggle(q,j,v);
            q.key^=pocket[c][k][q.hand[c][k]++];
        }
    }
    toggle(q,j,u);q.cell[j]=u;q.turn^=1;q.key^=1;
    return q;
}
/// 着地点を中心に向きを反転して攻撃駒を列挙する。仮に除いた駒は o で除外する。
inline Bits threats(const Pos& p,int c,int j,Bits o){
    auto a=step+(1-c)*16;
    auto t=p.types;
    Bits b=(a[P][j]&t[P])|(a[N][j]&t[N])|(a[S][j]&t[S])|(a[G][j]&t[G])
        |(a[K][j]&(t[K]|t[H]|t[D]));
    b|=cross(j,o)&(t[R]|t[D]);
    b|=diag(j,o)&(t[B]|t[H]);
    b|=lance(1-c,j,o)&t[L];
    return b&p.own[c]&o;
}
inline Bits checks(const Pos& p){return threats(p,1-p.turn,p.king[p.turn],occ(p));}
inline bool declaration(const Pos& p){
    int c=p.turn;
    if(rank(c,p.king[c])>=3)return false;
    Bits b=p.own[c]&zone[c];
    if(num(b)<11||checks(p))return false;
    int pts=num(b)-1+4*num(b&(p.types[R]|p.types[D]|p.types[B]|p.types[H]));
    for(int k=1;k<=R;k++)pts+=p.hand[c][k]*(k>=B?5:1);
    return pts>=28-c;
}
/// 最初の遮蔽駒が動いた時だけ、自玉の安全を改めて調べる。
inline Bits blockers(const Pos& p,int c){
    int s=p.king[c];
    Bits b=((cross(s,0)&(p.types[D]|p.types[R]))|(diag(s,0)&(p.types[B]|p.types[H]))
           |(line[s][c]&p.types[L]))&p.own[1-c],res=0;
    while(b){
        Bits x=between[s][pop(b)]&occ(p);
        if(!many(x))res|=x;
    }
    return res;
}
/// 合法手の上限に余裕を持たせた固定配列。
struct Moves{Move a[640]; int n=0;};
inline void generate(const Pos& p,Moves& out,bool tactical=false,bool trim=false,Bits given=~Bits(0)){
    int c=p.turn,e=1-c,s=p.king[c];
    Bits o=occ(p),check=given==~Bits(0)?checks(p):given,pinned=blockers(p,c),mask=full;
    if(check){
        tactical=false;
        mask=many(check)?0:check|between[s][low(check)];
    }
    Bits us=p.own[c],them=p.own[e],target=full&~us&~bit(p.king[e]);
    if(tactical){
        Bits pawns=us&p.types[P]&~pinned;
        us^=pawns;
        Bits hits=(c?pawns<<1:pawns>>1)&target;
        Bits promote=hits&zone[c];
        hits&=them;
        if(trim)hits&=~promote;
        while(promote){
            int j=pop(promote);
            out.a[out.n++]=make(j+(c?-1:1),j,true);
        }
        hits&=allow[c][P];
        while(hits){
            int j=pop(hits);
            out.a[out.n++]=make(j+(c?-1:1),j);
        }
    }
    while(us){
        int i=pop(us),u=p.cell[i],k=u&15;
        Bits dest=attack(u,i,o)&target;
        if(k==K){
            if(tactical)dest&=them;
            while(dest){
                int j=pop(dest);
                if(!threats(p,e,j,o^bit(i)))out.a[out.n++]=make(i,j);
            }
            continue;
        }
        dest&=mask;
        bool can=k<=R&&k!=G;
        Bits prom=can?dest&((zone[c]&bit(i))?full:zone[c]):0;
        if(tactical)dest&=them|prom;
        if(pinned&bit(i)){
            Bits test=dest;
            while(test){
                int j=pop(test);
                if(threats(p,e,s,(o^bit(i))|bit(j))&~bit(j))dest^=bit(j);
            }
            prom&=dest;
        }
        if(can){
            if(trim&&!check&&(k==P||k==R||k==B))dest&=~prom;
            while(prom)out.a[out.n++]=make(i,pop(prom),true);
            dest&=allow[c][k];
        }
        if(tactical)dest&=them;
        while(dest)out.a[out.n++]=make(i,pop(dest));
    }
    if(tactical)return;
    Bits empty=mask&~o;
    for(int k=P;k<=R;k++)if(p.hand[c][k]){
        Bits dest=empty&allow[c][k];
        if(k==P){
            dest&=fileFilter[p.files[c]];
            Bits head=dest&step[16*e+P][p.king[e]];
            if(head){
                Moves reply;
                generate(next(p,make(81+P,low(head))),reply);
                if(!reply.n)dest^=head;
            }
        }
        while(dest)out.a[out.n++]=make(81+k,pop(dest));
    }
}
inline std::string coord(int i){return {char('1'+i/9),char('a'+i%9)};}
inline std::string usi(Move m){
    if(!m)return "resign";
    return (drop(m)?std::string{glyph[src(m)-81],'*'}:coord(src(m)))+coord(dst(m))+(up(m)?"+":"");
}
inline Move readMove(const Pos& p,const std::string& s){
    Moves l;generate(p,l);
    for(int i=0;i<l.n;i++)if(usi(l.a[i])==s)return l.a[i];
    return 0;
}
/// SFEN の入力は候補局面上で検査し、無効時は例外で破棄する。
inline Pos parse(const std::string& str){
    std::istringstream in(str);
    Pos p{};
    std::string board,side,bag,misc;
    int ply,remain[]={0,18,4,4,4,4,2,2,2};
    auto need=[](bool v){if(!v)throw std::invalid_argument("SFEN");};
    need(bool(in>>board>>side>>bag>>ply)&&ply>0&&!(in>>misc));
    need(side=="b"||side=="w");
    p.key=p.turn=side=="w";
    auto code=[&](char a){
        auto k=std::string_view(glyph).find(std::toupper((unsigned char)a));
        need(k>0&&k<=K&&--remain[k]>=0);
        return int(k)+(a>='a'?16:0);
    };
    int f=8,y=0;
    bool plus=false;
    for(char a:board){
        if(a=='/'){need(!plus&&f==-1&&y<8);f=8;++y;}
        else if(a>='1'&&a<='9'){need(!plus);f-=a-'0';need(f>=-1);}
        else if(a=='+'){need(!plus);plus=true;}
        else{
            int i=f*9+y,u=code(a),k=u&15,c=u>>4;
            need(f>=0&&(!plus||(k<=R&&k!=G)));
            if(plus)u+=8;
            else if(k!=K){
                need(allow[c][k]&bit(i));
                if(k==P)need(!(p.files[c]>>f&1));
            }
            p.cell[i]=u;toggle(p,i,u);f--;plus=false;
        }
    }
    need(!plus&&f==-1&&y==8&&(p.types[K]&p.own[0])&&(p.types[K]&p.own[1]));
    int count=0;
    if(bag!="-")for(char a:bag){
        if(a>='0'&&a<='9'){count=count*10+a-'0';need(count>0&&count<=18);}
        else{
            int u=code(a),k=u&15,c=u>>4;
            need(k<=R&&!p.hand[c][k]);
            count=std::max(count,1);
            remain[k]-=count-1;need(remain[k]>=0);
            while(count--)p.key^=pocket[c][k][p.hand[c][k]++];
            count=0;
        }
    }
    need(!count&&!threats(p,p.turn,p.king[1-p.turn],occ(p)));
    return p;
}
}
