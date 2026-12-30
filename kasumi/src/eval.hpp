#pragma once
#include "board.hpp"
constexpr int price[]={0,100,310,335,460,535,810,970,0,555,550,545,550,0,1040,1220};
constexpr int features=8192;
int weights[features]={
#ifdef KASUMI_MODEL
#include KASUMI_MODEL
#endif
};
int distanceTo(int x,int y){return max(abs(fileOf(x)-fileOf(y)),abs(row(x)-row(y)));}
int offsetTo(int x,int y,int s){
    return (8+s*(row(x)-row(y)))*9+abs(fileOf(x)-fileOf(y));
}
// 同じ特徴番号を学習時には列挙し、対局時にはその場で加算する。
template<bool collect=false>
int evaluate(const Board& p,vector<int>* list=nullptr){
    int score=0;
    auto add=[&](int s,int id){
        if constexpr(collect) list->push_back(s*(id+1));
        else score+=s*weights[id];
    };
    int8_t control[2][143]{};
    int occupied[81],count=0;
    for(int x=23;x<=119;x++){
        int v=p.b[x];
        if(!v||v==wall)continue;
        occupied[count++]=x;
        int t=abs(v),s=v>0?1:-1,r=relative(x,s);
        int own=p.king[s<0],enemy=p.king[s>0],mob=0;
        add(s,t);
        add(s,40+t*45+(r-1)*5+abs(fileOf(x)-5));
        if(own)add(s,800+t*153+offsetTo(x,own,s));
        if(enemy)add(s,3300+t*153+offsetTo(x,enemy,s));
        for(int i=0;i<10;i++){
            int y=x;
            for(int j=reach[t][i];j;j--){
                y+=s*dirs[i];
                if(p.b[y]==wall)break;
                control[s<0][y]++;
                if(p.b[y]*s<=0)mob++;
                if(p.b[y])break;
            }
        }
        int value=price[t];
        if(t==8)value+=8*abs(fileOf(x)-5)+6*r;
        else{
            if(t==1)value+=4*(7-r);
            if(t==6||t==7||t>=14)value+=mob*5;
            if(t==4||t==5)value+=max(0,5-distanceTo(own,x))*11;
            if(t>=9)value+=max(0,7-distanceTo(enemy,x))*10;
            add(s,5800+t*20+min(mob,19));
        }
        score+=s*value;
    }
    for(int i=0;i<count;i++){
        int x=occupied[i],v=p.b[x],s=v>0?1:-1,t=abs(v);
        int a=control[s<0][x],b=control[s>0][x];
        add(s,6400+t*16+min(3,a)*4+min(3,b));
        if(a)score+=s*7;
        if(b&&!a)score-=s*(10+price[t]/16);
    }
    for(int s:{1,-1}){
        int k=p.king[s<0],pressure=0,escapes=0;
        for(int t=1;t<8;t++){
            int n=p.h[s<0][t];
            score+=s*n*(price[t]+(t==1?22:42));
            for(int i=0;i<n;i++)add(s,6200+t*20+i);
        }
        if(k)for(int dr=-2;dr<=2;dr++)for(int df=-2;df<=2;df++){
            int x=k+dr*11+df;
            if(unsigned(fileOf(k)+df-1)>=9||unsigned(row(k)+dr-1)>=9)continue;
            int a=control[s<0][x],b=control[s>0][x],t=p.b[x]*s;
            int z=max(abs(dr),abs(df));
            add(s,6700+(dr*s+2)*48+abs(df)*16+min(a,3)*4+min(b,3));
            if(z==1){
                if(!b&&t<=0)escapes++;
                if(b)pressure+=b+(b>=a);
                score+=s*(9*min(2,a)-19*b);
            }else score+=s*(3*min(2,a)-7*b);
        }
        score+=s*(escapes*8-pressure*min(pressure,10)*2);
        add(s,7000+min(pressure,15)*9+escapes);
    }
    add(p.s,0);
    return clamp(score*p.s+16,-24000,24000);
}
