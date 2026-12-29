#pragma once
#include "board.hpp"
namespace sa {
constexpr int piece[]={0,100,310,342,479,566,862,1020,16000,568,566,563,559,0,1108,1296};
constexpr int reserve[]={0,125,356,398,541,609,950,1140};
inline int trade(int k){return piece[k]+reserve[k&7];}
constexpr int width=18800;
inline int16_t params[width]={
#include "patterns.inc"
};
/// 係数を学習するための定数項と符号付き特徴番号。
struct Row {int offset=0;std::vector<int16_t> index;};
/// 玉を除く一重、二重、歩と小駒の利きを集めた集合。
struct Net {Bits one[2]{},two[2]{},pawn[2]{},minor[2]{};};
inline int16_t ownSquare[81][16][81],otherSquare[81][16][81];
inline int absolute(int k,int s){return 45*k+5*rank(s)+std::min(file(s),8-file(s));}
inline int relative(int k,int s,int king){
    return 153*k+17*abs(file(s)-file(king))+8+rank(s)-rank(king);
}
inline int defend(int k,int s,int j){
    if(k==K)return 11*rank(s)-13*std::min(file(s),8-file(s));
    if(k==G||k==S)return std::max(0,5-dist[s][j])*18;
    if(k==P)return 6*(6-rank(s));
    return 0;
}
inline int attack(int k,int s,int j){
    int units=k>=9?24:k==K?0:k>=N?9:4;
    return units*std::max(0,5-dist[s][j]);
}
inline void initValue(){
    for(int j=0;j<81;j++)for(int k=1;k<=15;k++)for(int s=0;s<81;s++){
        int rel=relative(k,s,j);
        ownSquare[j][k][s]=piece[k]+defend(k,s,j)+params[absolute(k,s)]+params[800+rel];
        otherSquare[j][k][s]=attack(k,s,j)+params[3300+rel];
    }
}
/// 学習時は番号を出力し、対局時は両玉の位置ごとに展開済みの表を合算する。
template<bool collect,bool learned> inline int valueOf(const Board& b,Net& a,Row* row){
    int constant=23,add=0;
    Bits busy=all(b);
    for(int c:{0,1}){
        int side=c==b.turn?1:-1;
        auto append=[&](int n){
            if constexpr(collect)row->index.push_back(side*n);
            if constexpr(learned)add+=side*params[n];
        };
        int me=home(b.king[c],c),op=home(b.king[1-c],c);
        Bits q=b.occupancy[c],pp=q&b.kind[P];
        a.one[c]=a.pawn[c]=a.minor[c]=c?pp<<1:pp>>1;
        int base=0;
        if constexpr(learned&&!collect){
            // 歩の利きは全筋分計算済み。位置表と接触だけをまとめて取り出す。
            q^=pp;
            auto us=ownSquare[me][P],them=otherSquare[op][P];
            while(pp){
                int t=home(next(pp),c);
                base+=us[t]+them[t];
            }
            Bits pawnContacts=busy&a.pawn[c];
            while(pawnContacts){
                int v=b.sq[next(pawnContacts)];
                base+=params[6200+((c!=(v&1))*256+16*P+type(v))*6+1];
            }
        }
        while(q){
            int s=next(q),t=home(s,c),man=b.sq[s],k=type(man);
            if constexpr(collect||!learned){
                base+=piece[k]+defend(k,t,me)+attack(k,t,op);
                append(absolute(k,t));append(800+relative(k,t,me));append(3300+relative(k,t,op));
            }else add+=side*(ownSquare[me][k][t]+otherSquare[op][k][t]);
            if(k==K)continue;
            Bits effect=reach(man,s,busy);
            if(k!=P){
                a.two[c]|=effect&a.one[c];
                a.one[c]|=effect;
                if(k<=S)a.minor[c]|=effect;
                int space=len(effect&~b.occupancy[c]);
                if((k&7)>=B)base+=space*6;
                append(5800+19*k+std::min(18,space));
            }
            if constexpr(learned){
                // 駒の連携を近い前方、近い後方、横、遠い射線の向きに分解。
                Bits ends=effect&busy;
                while(ends){
                    int x=next(ends),v=b.sq[x];
                    int axis=rank(s)==rank(x)?0:(home(x,c)%9<rank(t)?1:2);
                    int cat=axis+3*(dist[s][x]>1);
                    append(6200+((c!=(v&1))*256+16*k+type(v))*6+cat);
                }
            }
        }
        for(int k=P;k<K;k++){
            int n=b.held[pc(k,c)];
            if(!n)continue;
            base+=n*reserve[k];
            append(9300+k*20+n);
            append(9480+k);
        }
        constant+=side*base;
    }
    for(int c:{0,1}){
        int d=c^1,side=c==b.turn?1:-1,target=b.king[d];
        auto append=[&](int n){
            if constexpr(collect)row->index.push_back(side*n);
            if constexpr(learned)add+=side*params[n];
        };
        Bits hit=a.one[c],def=a.one[d],rim=step[pc(K,d)][target];
        Bits better=(hit&~def)|(a.two[c]&~a.two[d]);
        Bits nobody=rim&~busy,undefended=nobody&~def;
        int escape=len(nobody&~hit),weak=len(undefended),pressure=len(rim&hit);
        int strong=len(rim&better),defense=len(rim&def),repeat=len(rim&a.two[c]);
        int base=25*pressure+21*strong+18*repeat-15*defense+6*len(zone[c]&better);
        int hand=(b.held[pc(G,c)]>0)+2*(b.held[pc(S,c)]>0)+4*(b.held[pc(N,c)]>0)
                +8*(b.held[pc(B,c)]+b.held[pc(R,c)]>0);
        base+=(hand?14:5)*(weak-escape);
        append(9500+81*hand+9*escape+weak);
        append(10800+81*hand+9*strong+repeat);
        append(12100+9*pressure+defense);
        append(12200+9*weak+len(rim&def&a.two[d]));
        append(12300+len(zone[c]&hit));append(12330+len(zone[c]&a.two[c]));append(12360+len(zone[c]&better));
        Bits men=b.occupancy[d]&~bit(target);
        if constexpr(!learned)men&=hit;
        while(men){
            int i=next(men);
            Bits x=bit(i);
            int k=type(b.sq[i]);
            int times=bool(x&hit)+bool(x&a.two[c]),guards=bool(x&def)+bool(x&a.two[d]);
            if(times&&!guards)base+=k==P?10:42;
            int detail=bool(x&a.pawn[c])+2*bool(x&a.minor[c])+4*bool(x&a.pawn[d]);
            append(12400+k*72+8*(3*times+guards)+detail);
            if constexpr(learned){
                // 攻撃と守備の競合が玉に近い場合と離れている場合を区別する。
                if(times)append(13600+36*k+6*std::min(5,int(dist[i][target]))+3*(times-1)+guards);
            }
        }
        if constexpr(learned){
            Bits goodDrop=~busy&~def&(~rim|hit);
            int kinds=0;
            for(int k=P;k<K;k++)if(b.held[pc(k,c)]){
                Bits squares=reach(pc(k,d),target,busy)&legal[c][k]&goodDrop;
                if(k==P)squares&=lane[b.files[c]];
                append(14200+81*k+9*std::min(8,len(squares))+escape);
                kinds+=squares!=0;
            }
            append(14900+81*kinds+9*strong+escape);
            append(15600+81*(side==1)+9*kinds+weak);
            // 玉の近くで利きが優勢な侵入駒を直接数える。
            Bits around=disk[target]&b.occupancy[c];
            int backed=std::min(8,len(around&better));
            int closeAttack=std::min(8,len(around&hit));
            append(15800+81*hand+9*backed+defense);
            append(17100+9*closeAttack+escape);
            append(17200+9*len(rim&a.minor[c])+len(rim&a.minor[d]));
            // 双方の手番で異なる詰めろの切迫度。
            append(17300+81*(side==1)+9*escape+strong);
            append(17500+81*(side==1)+9*len(undefended&hit)+repeat);
            append(17700+9*std::min(8,len(disk[target]&better))+weak);
            append(17800+9*len(rim&b.occupancy[c])+len(rim&b.occupancy[d]));
        }
        constant+=side*base;
    }
    if constexpr(collect)row->offset=constant;
    return constant+add;
}
inline int evaluate(const Board& b,Row* row=nullptr){
    Net a;
    return row?valueOf<true,true>(b,a,row):valueOf<false,true>(b,a,nullptr);
}
}
