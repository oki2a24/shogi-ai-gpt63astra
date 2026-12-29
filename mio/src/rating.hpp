#pragma once
#include "board.hpp"
#include <vector>
namespace mio {
inline constexpr int worth[]={0,100,290,330,465,555,790,960,16000,550,555,555,560,0,1010,1190};
inline constexpr int reserve[]={0,116,326,383,503,578,854,1050};
inline int swing(int k){return worth[k]+reserve[k&7];}
inline constexpr int fields=13000;
inline int16_t weight[fields]={
#include "data.inc"
};
/// 学習時のみ使用する手番視点の特徴番号列。負数は相手側を表す。
struct Trace{int base=0;std::vector<int16_t> list;};
/// 一重・二重・歩の利きと、王手駒を安全に打てる空きマス。
struct Control{Bits one[2]{},two[2]{},foot[2]{},safe[2]{};};
inline int16_t home[81][16][81],away[81][16][81];
inline uint16_t ringPos[2][81][81];
inline int place(int k,int s){return 16+k*45+std::min(s/9,8-s/9)*9+s%9;}
inline int pairId(int k,int s,int j){return k*153+abs(s/9-j/9)*17+8+s%9-j%9;}
inline void prepare(){
    for(int c:{0,1})for(int i=0;i<81;i++)for(int j=0;j<81;j++){
        int d=3*(1+rank(c,i)-rank(c,j))+1+(i/9-j/9)*(j/9<4?1:-1);
        ringPos[c][j][i]=uint16_t(9600+d*162);
    }
    for(int j=0;j<81;j++)for(int k=P;k<=D;k++)for(int i=0;i<81;i++){
        int ix=pairId(k,i,j);
        home[j][k][i]=weight[place(k,i)]+weight[750+ix];
        away[j][k][i]=weight[3200+ix];
        if(k==K)home[j][k][i]+=5*(i%9)-9*(4-abs(i/9-4));
        else{
            home[j][k][i]+=worth[k];
            if(k==P)home[j][k][i]+=4*(6-i%9)+(i%9<=3?17:0);
            if(k==G||k==S)home[j][k][i]+=std::max(0,4-int(dist[i][j]))*17;
            if(k>=G||k==S)away[j][k][i]+=std::max(0,5-int(dist[i][j]))*(k>=T?20:10);
        }
    }
}
/// 駒の絶対・相対配置、利きの重複、王手候補と退路を加算する。
template<bool trace> inline int evaluate(const Pos& p,Trace* t,Control& a){
    Bits o=occ(p);
    int score=0,base=0;
    for(int c:{0,1}){
        int sign=c==p.turn?1:-1,e=c^1,j=p.king[c],z=p.king[e];
        auto add=[&](int id){
            if constexpr(trace)t->list.push_back(sign*id);
            score+=sign*weight[id];
        };
        Bits us=p.own[c];
        int ours=rel(c,j),theirs=rel(c,z);
        if constexpr(!trace){
            Bits pawns=us&p.types[P];
            us^=pawns;
            a.one[c]=a.foot[c]=c?pawns<<1:pawns>>1;
            while(pawns){
                int s=rel(c,pop(pawns));
                score+=sign*(home[ours][P][s]+away[theirs][P][s]);
            }
        }
        while(us){
            int i=pop(us),u=p.cell[i],k=u&15,s=rel(c,i);
            if constexpr(trace){
                add(place(k,s));add(750+pairId(k,s,ours));add(3200+pairId(k,s,theirs));
            }else score+=sign*(home[ours][k][s]+away[theirs][k][s]);
            if(k==K){
                if constexpr(trace)base+=sign*(5*(s%9)-9*(4-abs(s/9-4)));
                continue;
            }
            int w=worth[k],r=s%9;
            Bits b=attack(u,i,o);
            a.two[c]|=a.one[c]&b;a.one[c]|=b;
            if(k==P){a.foot[c]|=b;w+=4*(6-r)+(r<=3?17:0);}
            else{
                if(k==G||k==S)w+=std::max(0,4-int(dist[i][j]))*17;
                if(k>=G||k==S)w+=std::max(0,5-int(dist[i][z]))*(k>=T?20:10);
                int mobility=num(b&~p.own[c]);
                if(k==B||k==R||k>=H)base+=sign*5*mobility;
                add(5650+k*18+std::min(17,mobility));
            }
            if constexpr(trace)base+=sign*w;
        }
        for(int k=1;k<=R;k++)if(int n=p.hand[c][k]){
            base+=sign*reserve[k]*n;
            add(5950+20*k+n);
            add(6120+k);
        }
    }
    for(int c:{0,1}){
        int sign=c==p.turn?1:-1,e=1-c,z=p.king[e];
        auto add=[&](int id){
            if constexpr(trace)t->list.push_back(sign*id);
            score+=sign*weight[id];
        };
        Bits ring=step[K][z], loose=ring&~a.one[e];
        Bits hard=a.one[c]&~a.one[e],wins=hard|(a.two[c]&~a.two[e]);
        Bits free=ring&~p.own[e]&~(a.one[c]|p.own[c]);
        a.safe[c]=loose&a.one[c]&~o;
        int pressure=num(ring&a.one[c]),superior=num(ring&wins),esc=num(free);
        int val=pressure*19+superior*22+num(ring&a.two[c])*16-num(ring&a.one[e])*12;
        int force=(p.hand[c][G]>0)+2*(p.hand[c][S]>0)+4*(p.hand[c][N]>0)
                  +8*(p.hand[c][B]>0)+16*(p.hand[c][R]>0);
        add(6140+force*81+esc*9+superior);
        add(8740+pressure*9+esc);
        add(8830+superior*9+num(ring&a.one[e]));
        add(8920+std::min(23,num(zone[c]&wins)));
        add(8950+std::min(23,num(a.two[c]&zone[c])));
        Bits v=p.own[e]&~p.types[K];
        while(v){
            int i=pop(v),k=p.cell[i]&15;
            Bits m=bit(i);
            int def=!!(a.one[e]&m)+!!(a.two[e]&m);
            int atk=!!(a.one[c]&m)+!!(a.two[c]&m);
            add(9000+36*k+12*def+4*atk+2*!!(a.foot[c]&m)+!!(a.foot[e]&m));
            if(atk&&!def)val+=(k==P?14:36);
        }
        Bits r=ring;
        while(r){
            int i=pop(r);
            Bits b=bit(i);

            int code=!!(a.one[c]&b)+!!(a.two[c]&b)+3*(!!(a.one[e]&b)+!!(a.two[e]&b));
            int who=(p.own[e]&b)?1+p.cell[i]%16:(p.own[c]&b)?17:0;
            add(ringPos[e][z][i]+who*9+code);
        }
        Bits close=0;
        for(int k=P;k<=R;k++)if(p.hand[c][k]){
            Bits options=attack(16*e+k,z,o)&~o&allow[c][k];
            if(k==P)options&=fileFilter[p.files[c]];
            Bits protectedChecks=options&~a.one[e]&(~ring|a.one[c]);
            close|=protectedChecks;
            add(11100+k*81+esc*9+std::min(8,num(protectedChecks)));
        }
        int cnt=std::min(8,num(close));
        add(11800+cnt*81+esc*9+superior);
        if(cnt)val+=(5-std::min(5,esc))*(11+cnt*5);
        if(c==p.turn){
            add(12600+cnt*9+esc);
            add(12690+pressure*9+superior);
            val+=18;
        }
        base+=sign*val;
    }
    if constexpr(trace)t->base=base;
    return base+score;
}
inline int rate(const Pos& p,Trace* t=nullptr){
    Control a;
    return t?evaluate<true>(p,t,a):evaluate<false>(p,nullptr,a);
}
}
