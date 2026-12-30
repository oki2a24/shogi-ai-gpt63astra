#pragma once
#include "shogi.h"

namespace tk {
constexpr int points[]={0,100,301,328,461,548,802,960,18000,565,560,568,574,0,1050,1230};
constexpr int pocket[]={0,118,340,370,514,598,885,1030};
constexpr int dims=24400;
inline int weight[dims]={
#ifndef SEED
#include "learned.inc"
#endif
};
inline int32_t loc[2][81][32][81];
inline int absolute(int k,int s){
    return k*45+row(s)*5+min(file(s),8-file(s));
}
inline int relative(int enemy,int k,int t,int s){
    return 720+((enemy*16+k)*17+8+row(s)-row(t))*9+abs(file(s)-file(t));
}
inline int positional(int k,int s,int a,int b){
    int up=8-row(s),middle=4-abs(file(s)-4);
    int own=dist[s][a],away=dist[s][b];
    if(k==K)return -abs(8-row(s))*4-6*middle;
    if(k==P)return up*5+middle;
    int score=k>=PP?up*7:up*2;
    if(k==G||k==S||k>=PP)score+=max(0,5-own)*(k==G?19:12);
    if(k>=S)score+=max(0,5-away)*(k>=PP?24:9);
    return score+middle*2;
}
inline void initEval(){
    for(int u=1;u<32;u++)for(int t=0;t<81;t++)for(int s=0;s<81;s++){
        int k=kind(u),c=side(u),i=orient(s,c),j=orient(t,c);
        int own=max(0,5-int(dist[i][j]))*((k==G)?19:12);
        if(k!=G&&k!=S&&k<PP)own=0;
        loc[0][t][u][s]=points[k]+positional(k,i,i,j)-((k==G)?95:(k==S||k>=PP?60:0))
            +weight[absolute(k,i)]+weight[relative(1,k,j,i)];
        loc[1][t][u][s]=own+weight[relative(0,k,j,i)];
    }
}
inline int code(int k){return k>=PP&&k<=PS?PP:k;}
inline int rankByValue(int k){return k==P?0:k==L||k==N?1:k==S||k==G||k==PP?2:3;}
inline Bits pawnCover(Bits z,int c){return c?(z<<9)&all:z>>9;}
/// 区分別の利きと、二重以上の利き。取り合いと玉周りの両方で使う。
struct Net{
    Bits hit,multi,cheap,foot,close;
};
template<bool train=false>
inline int evaluate(const Board& b,vector<int>* terms=nullptr){
    int v[2]{};
    Bits o=occupied(b);
    Net net[2]{};
    int pov=b.us;
    for(int c:{0,1}){
        int& sum=v[c];int e=c^1,a=b.king[c],t=b.king[e];
        auto add=[&](int idx){
            if constexpr(train)terms->push_back((idx+1)*(c==pov?1:-1));
            else sum+=weight[idx];
        };
        Net& h=net[c];
        Bits troops=b.army[c],pawns=troops&b.pawns;
        h.hit=h.foot=pawnCover(pawns,c);h.cheap=h.hit;
        Bits pieces=troops;
        while(pieces){
            int s=pop(pieces),u=b.a[s],k=kind(u);
            if constexpr(train){
                int i=orient(s,c),j=orient(a,c),l=orient(t,c);
                sum+=points[k]+positional(k,i,j,l);
                add(absolute(k,i));add(relative(0,k,j,i));add(relative(1,k,l,i));
            }else sum+=loc[0][t][u][s]+loc[1][a][u][s];
            if(k==P)continue;
            Bits hits=cover(u,s,o);
            h.multi|=h.hit&hits;h.hit|=hits;
            if(k==L||k==N||k==S)h.cheap|=hits;
            if(k==G||k==S||k==K||k>=PP)h.close|=hits;
            if(k==L||k==B||k==R||k==D||k==H){
                int free=count(hits&~troops);
                sum+=free*(k==L?2:6);
                add(5620+k*32+free);
                add(6140+k*10+count(hits&step[K][t]));
            }
            // 近接する駒の組。相手側の駒との接触も自分側から見た方向で区別する。
            Bits adj=step[K][s]&o;
            while(adj){
                int j=pop(adj);
                int dir=(row(j)-row(s))*(c?-1:1)*2+2+(file(j)!=file(s));
                int w=b.a[j]^(16*c);
                add(6300+(code(k)*32+w)*6+dir);
            }
        }
        for(int k=1;k<=7;k++)if(int n=b.hand[c][k]){
            sum+=pocket[k]*n;
            add(9400+k*20+n);
        }
    }
    for(int c:{0,1}){
        int& sum=v[c];int e=1-c,t=b.king[e],a=b.king[c];
        auto add=[&](int idx){
            if constexpr(train)terms->push_back((idx+1)*(c==pov?1:-1));
            else sum+=weight[idx];
        };
        Net h=net[c],g=net[e];
        Bits ring=step[K][t],inner=ring|bit(t);
        Bits strong=h.multi&~g.multi;
        Bits safe=~g.hit|strong;
        Bits contact=(b.army[c]&~b.pawns&~bit(a))|(b.army[c]&g.hit&b.pawns);
        while(contact){
            int s=pop(contact),k=code(kind(b.a[s]));Bits z=bit(s);
            int us=bool(h.hit&z)+bool(h.multi&z),them=bool(g.hit&z)+bool(g.multi&z);
            int threat=(us*3+them)*3+(g.foot&z?2:g.cheap&z?1:0);
            add(9600+((k*6+min(5,int(dist[a][s])))*27)+threat);
            add(12200+((k*6+min(5,int(dist[t][s])))*27)+threat);
            if(them&&(!us||g.foot&z))sum-=points[k]/(us?15:10);
            if(us&&k!=P)sum+=8;
        }
        int exits=count(ring&~b.army[e]&~h.hit);
        int press=count(h.hit&ring),force=count(strong&ring);
        int units=count(wide[t]&b.army[c]&~b.pawns),backed=count(wide[t]&b.army[c]&h.hit);
        int guards=count(wide[t]&b.army[e]&(b.golds|b.silvers));
        int grip=count(inner&h.hit&safe);
        sum+=press*16+force*17+grip*12-exits*17+backed*14-guards*11;
        add(14800+press*10+exits);
        add(14900+min(9,backed)*10+exits);
        add(15000+min(9,units)*10+guards);
        add(15100+min(9,units)*10+grip);
        add(15200+grip*10+guards);
        add(15300+count(g.multi&ring)*10+force);
        add(15400+count(h.close&ring)*10+count(g.close&ring));
        Bits vacancies=ring&~o;
        int options=0;
        for(int k=1;k<=7;k++)if(b.hand[c][k]){
            Bits holes=cover(man(e,k),t,o)&~o&~dead[man(c,k)];
            if(k==P&&(b.army[c]&b.pawns&columns[file(t)]))holes=0;
            int support=count(holes&safe&(h.hit|~ring));
            options+=min(2,support);
            add(15500+k*100+exits*10+min(support,9));
            add(16300+k*100+press*10+guards);
            add(17100+k*100+min(9,backed)*10+count(vacancies&h.hit));
            if(support)sum+=13+(8-exits)*3;
        }
        add(17900+min(options,15)*10+exits);
        // 玉周囲の8方向で、駒の種類と攻守の数を対応させる。
        while(ring){
            int s=pop(ring);Bits z=bit(s);
            int dir=(row(s)-row(t))*(c?-1:1)*2+2+(file(s)!=file(t));
            int u=b.a[s]?(b.a[s]^(16*c)):0;
            int d=bool(z&h.hit)+bool(z&h.multi),f=bool(z&g.hit)+bool(z&g.multi);
            add(18100+((dir*32+u)*3+d)*3+f);
            add(19900+((dir*10+exits)*3+d)*3+f);
        }
        Bits fields=h.hit&~b.army[c];
        add(20500+min(79,count(fields)));
        add(20600+count(fields&zone[c]));
        add(20700+count((h.hit&~g.hit)&zone[c]));
        add(20800+count(strong&zone[c]));
        sum+=2*count(fields)+3*count(fields&zone[c]);
        int held=0;
        for(int k=1;k<=7;k++)held|=int(b.hand[c][k]>0)<<(k-1);
        add(20900+held*10+exits);
        add(22200+held*10+min(9,grip));
        add(23500+count(b.pawns&b.army[c])*20+min(19,int(b.hand[c][P])));
        if(zone[c]&bit(a))sum+=count(zone[c]&b.army[c])*27;
    }
    return v[pov]-v[pov^1]+26;
}
}
