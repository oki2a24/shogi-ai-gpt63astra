#pragma once
#include "game.h"
namespace hibiki {
// 駒の交換では盤上から取り去る価値と、持駒で得る価値を合わせる。
constexpr int value[]={0,100,305,355,481,851,1012,573,15000,559,562,565,570,1080,1280};
constexpr int handValue[]={0,129,349,413,530,924,1112,612};
inline int stake(int k){return value[k]+handValue[k&7];}
constexpr int dimension=15100;
inline int16_t parameters[dimension]={
#include "coeff.inc"
};
/// 手番側を正、相手を負とする学習特徴。各局面の固定点も保存する。
struct Sample{
    int fixed=0;
    std::vector<int16_t> terms;
};
/// 玉以外による利き。攻めと守りの競合や、一手詰め候補の選択に用いる。
struct Cover{
    Map once[2]{},twice[2]{},cheap[2]{},pawn[2]{};
};
inline int16_t defenseTable[81][15][81],attackTable[81][15][81];
inline int absolute(int k,int i){
    return k*45+(i/9)*5+std::min(i%9,8-i%9);
}
inline int relative(int k,int i,int king){
    return 153*k+(8+i/9-king/9)*9+abs(i%9-king%9);
}
inline int guardBonus(int k,int i,int j){
    if(k==King)return 7*(i/9)-16*std::min(i%9,8-i%9);
    if(k==Pawn)return 4*(6-i/9)+(i/9<4?12:0);
    if(k==Silver||k==Gold)return 22*std::max(0,4-distance[i][j]);
    return 0;
}
inline int assault(int k,int i,int j){
    if(k==King||k<Pawn+2)return 0;
    return std::max(0,5-distance[i][j])*(k>=9?21:9);
}
inline void prepare(){
    for(int j=0;j<81;j++)for(int k=1;k<=Dragon;k++)for(int i=0;i<81;i++){
        int a=relative(k,i,j);
        defenseTable[j][k][i]=value[k]+guardBonus(k,i,j)+parameters[absolute(k,i)]+parameters[700+a];
        attackTable[j][k][i]=assault(k,i,j)+parameters[3000+a];
    }
}
/// 序盤の自己対局だけは学習係数を省く。利きの分布と玉の安全度の基本点は共通。
template<bool trace,bool fitted>
inline int appraise(const State& s,Cover& zone,Sample* sample){
    Map occ=occupied(s);
    int total=0,fixed=0;
    for(int turn=0;turn<2;turn++){
        int c=turn^s.side,other=c^1,sign=turn?-1:1;
        int home=orient(c,s.king[c]),enemy=orient(c,s.king[other]);
        auto emit=[&](int id){
            if constexpr(trace)sample->terms.push_back(sign*id);
            if constexpr(fitted)total+=sign*parameters[id];
        };
        Map pieces=s.army[c],pawns=pieces&s.groups[Pawn];
        zone.once[c]=zone.pawn[c]=zone.cheap[c]=c?pawns<<9:pawns>>9;
        while(pieces){
            int i=take(pieces),piece=s.at[i],k=piece&15,r=orient(c,i);
            if constexpr(trace||!fitted){
                fixed+=sign*(value[k]+guardBonus(k,r,home)+assault(k,r,enemy));
                emit(absolute(k,r));emit(700+relative(k,r,home));emit(3000+relative(k,r,enemy));
            }else{
                total+=sign*(defenseTable[home][k][r]+attackTable[enemy][k][r]);
            }
            if(k==King)continue;
            Map hits=reach(piece,i,occ);
            if(k!=Pawn){
                zone.twice[c]|=hits&zone.once[c];
                zone.once[c]|=hits;
                if(k<=Silver)zone.cheap[c]|=hits;
                int moves=count(hits&~s.army[c]);
                if(major(k))fixed+=sign*moves*6;
                emit(5350+18*k+std::min(17,moves));
            }
            if constexpr(fitted){
                // 利きの終点を味方への支えと敵への当たりに分け、相対方向も学習する。
                Map links=hits&occ;
                while(links){
                    int t=take(links),v=s.at[t];
                    int direction=(i/9==t/9?0:orient(c,t)<r?1:2)+3*(distance[i][t]>1);
                    int id=((v>>4)!=c)*1350+(15*k+(v&15))*6+direction;
                    emit(5700+id);
                }
            }
        }
        for(int k=1;k<=Gold;k++){
            int n=s.pocket[c][k];
            if(!n)continue;
            fixed+=sign*n*handValue[k];
            emit(8400+k*20+n);
            emit(8580+k);
        }
    }
    for(int turn=0;turn<2;turn++){
        int c=turn^s.side,enemy=1-c,sign=turn?-1:1,target=s.king[enemy];
        auto emit=[&](int id){
            if constexpr(trace)sample->terms.push_back(sign*id);
            if constexpr(fitted)total+=sign*parameters[id];
        };
        Map ring=jumps[King][target];
        Map pressure=zone.once[c],support=zone.once[enemy];
        Map strong=(pressure&~support)|(zone.twice[c]&~zone.twice[enemy]);
        Map holes=ring&~support&~occ;
        int danger=count(ring&pressure),over=count(strong&ring),doubleHit=count(zone.twice[c]&ring);
        int exits=count(ring&~(pressure|occ));
        int base=turn?0:28;
        base+=danger*22+over*19+doubleHit*17-14*count(ring&support);
        base+=count(camp[c]&strong)*5;
        auto h=s.pocket[c];
        int hand=(h[Gold]>0)+2*(h[Silver]>0)+4*(h[Knight]>0)+8*!!(h[Rook]+h[Bishop]);
        base+=(hand?11:4)*(count(holes)-exits);
        emit(8600+hand*81+9*exits+count(holes));
        emit(9900+hand*81+9*over+doubleHit);
        emit(11200+9*danger+count(ring&support));
        emit(11300+9*exits+count(holes&pressure));
        emit(11400+std::min(27,count(pressure&camp[c])));
        emit(11430+std::min(27,count(strong&camp[c])));
        emit(11460+std::min(27,count(zone.twice[c]&camp[c])));
        if(!turn)emit(11500+9*over+exits);
        Map loose=s.army[enemy]&~square(target);
        if constexpr(!fitted)loose&=pressure;
        while(loose){
            int i=take(loose),k=s.at[i]&15;
            Map bit=square(i);
            int attacks=bool(pressure&bit)+bool(zone.twice[c]&bit);
            int defends=bool(support&bit)+bool(zone.twice[enemy]&bit);
            if(attacks&&!defends)base+=k==Pawn?13:37;
            int context=bool(zone.pawn[c]&bit)+2*bool(zone.cheap[c]&bit)+4*bool(zone.pawn[enemy]&bit);
            emit(11600+72*k+8*(3*attacks+defends)+context);
        }
        if constexpr(fitted){
            // 相手玉から2マスまでの攻め駒が分断されていないかを調べる。
            Map near=ring|jumps[Knight+enemy*16][target];
            int defended=count(near&s.army[c]&pressure);
            int rivals=count(near&s.army[enemy]&support);
            emit(12700+11*defended+rivals);
            int openChecks=0;
            for(int k=1;k<=Gold;k++)if(h[k]){
                Map cells=reach(k+16*enemy,target,occ)&permitted[c][k]&~occ;
                if(k==Pawn)cells&=freeFiles[s.columns[c]];
                int n=std::min(8,count(cells&~support&(~ring|pressure)));
                emit(12900+k*81+n*9+exits);
                openChecks+=!!n;
            }
            emit(13600+openChecks*81+exits*9+over);
            emit(14300+turn*81+9*openChecks+exits);
            emit(14500+9*count(zone.cheap[c]&ring)+count(zone.cheap[enemy]&ring));
        }
        fixed+=sign*base;
    }
    if constexpr(trace)sample->fixed=fixed;
    return total+fixed;
}
inline int score(const State& s,Sample* out=nullptr){
    Cover c;
    return out?appraise<true,true>(s,c,out):appraise<false,true>(s,c,nullptr);
}
}
