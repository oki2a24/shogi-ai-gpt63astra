#pragma once
#include "position.h"
#include <algorithm>
namespace hayate::learn {
// 持ち駒、盤上の絶対位置、両玉からの相対位置、利きの状態を別々に数える。
constexpr int Area=45;
constexpr int Self=16*Area,Enemy=Self+16*Area;
constexpr int Attack=Enemy+16*Area,Stock=Attack+16*8,Tempo=Stock+24;
constexpr int Dim=Tempo+1;
constexpr int absolute(int x){return x<0?-x:x;}
inline int square(int at){return at/9*5+absolute(at%9-4);}
inline int relation(int c,int k,int at){
    int rank=c?k/9-at/9:at/9-k/9;
    return std::clamp(rank+4,0,8)*5+std::min(absolute(at%9-k%9),4);
}
/// 学習・照合用の素朴な列挙。先手は正、後手は負で出力する。
template<typename Emit>
void features(const Position& p,Emit add){
    Set cover[2]={},army[2]={};
    for(int c=0;c<2;c++){
        int sign=c?-1:1;
        Set pieces=p.side[c];
        army[c]=pieces&~p.units[K];
        while(pieces){
            int at=take(pieces),t=type(p.cell[at]);
            cover[c]|=attack(p.cell[at],at,p.occ());
            add(t*Area+square(view(at,c)),sign);
            if(t!=K){
                if(p.king[c]!=None)add(Self+t*Area+relation(c,p.king[c],at),sign);
                if(p.king[1-c]!=None)add(Enemy+t*Area+relation(c,p.king[1-c],at),sign);
            }
        }
        for(int t=P;t<=R;t++)if(p.hand[c][t]){
            add(Stock+t,sign);
            for(int i=1;i<p.hand[c][t];i++)add(Stock+8+t,sign);
            add(Stock+16+t,p.turn?-1:1);
        }
    }
    for(int c=0;c<2;c++){
        Set hit=army[c]&cover[c^1];
        Set enemy=p.pieces(1-c,P);
        Set pawn=c?enemy>>9:(enemy<<9)&Full;
        while(hit){
            int at=take(hit),t=type(p.cell[at]);
            add(Attack+t*8+4*(p.turn==c)+2*bool(one(at)&cover[c])+bool(one(at)&pawn),c?-1:1);
        }
    }
    add(Tempo,p.turn?-1:1);
}
}
