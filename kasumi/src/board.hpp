#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <vector>
using namespace std;
using Key=uint64_t;
constexpr char names[]=" PLNSGBRK";
const string start="lnsgkgsnl/1r5b1/ppppppppp/9/9/9/PPPPPPPPP/1B5R1/LNSGKGSNL b - 1";
constexpr int wall=32, promote=65536;
constexpr int dirs[]={-11,-12,-10,-1,1,10,12,11,-23,-21};
int row(int x){return x/11-1;}
int fileOf(int x){return x%11;}
int relative(int x,int s){return s>0?row(x):10-row(x);}
int base(int t){return t>8?t-8:t;}
int from(int m){return m>>8&255;}
int to(int m){return m&255;}
string square(int x){return {char('0'+10-fileOf(x)),char('a'+row(x)-1)};}
string usi(int m){
    int a=from(m);
    return (a<8?string{names[a],'*'}:square(a))+square(to(m))+(m&promote?"+":"");
}
// 各方向に最大何マス進めるか。後手は方向の符号を反転する。
constexpr int reach[16][10]={
 {},{1},{8},{0,0,0,0,0,0,0,0,1,1},{1,1,1,0,0,1,1},
 {1,1,1,1,1,0,0,1},{0,8,8,0,0,8,8},{8,0,0,8,8,0,0,8},
 {1,1,1,1,1,1,1,1},{1,1,1,1,1,0,0,1},{1,1,1,1,1,0,0,1},
 {1,1,1,1,1,0,0,1},{1,1,1,1,1,0,0,1},{},
 {1,8,8,1,1,8,8,1},{8,1,1,8,8,1,1,8}};
Key salt(int x){
    Key v=(x+1)*0x9e3779b97f4a7c15ULL;
    v=(v^(v>>30))*0xbf58476d1ce4e5b9ULL;
    return v^(v>>27);
}
Key pieceKey(int x,int t){return t?salt(32*x+t+16):0;}
Key handKey(int s,int t){return salt(5000+16*s+t);}
/// 壁付き盤、両者の持駒、玉位置と手番込みの局面識別子。
struct Board{
    int8_t b[143],h[2][8]{};
    int king[2]{},s=1;
    Key key=0;
};
Board parse(string line){
    Board p{};
    fill_n(p.b,143,wall);
    istringstream in(line);
    string board,turn,hand;
    if(!(in>>board>>turn>>hand)||(turn!="b"&&turn!="w"))throw 1;
    int r=1,f=1,u=0,n=0;
    for(char c:board){
        if(c=='/'&&f==10&&!u){r++;f=1;continue;}
        if(c=='+'&&!u){u=8;continue;}
        int t=string(names).find(toupper(c));
        bool empty=c>='1'&&c<='9';
        if((!empty&&t<1)||(u&&(empty||t==5||t==8)))throw 1;
        int k=empty?c-'0':1;
        while(k--){
            if(f>9||r>9)throw 1;
            int x=11*(r+1)+f++,v=empty?0:(isupper(c)?1:-1)*(t+u);
            p.b[x]=v;p.key^=pieceKey(x,v);
            if(abs(v)==8)p.king[v<0]=x;
        }
        u=0;
    }
    if(r!=9||f!=10||u)throw 1;
    if(turn=="w"){p.s=-1;p.key=~p.key;}
    if(hand!="-")for(char c:hand){
        if(isdigit(c)){n=n*10+c-'0';if(n>18)throw 1;continue;}
        int t=string(names).find(toupper(c)),s=isupper(c)?1:-1;
        if(t<1||t>7||p.h[s<0][t])throw 1;
        p.h[s<0][t]=max(1,n);p.key+=s*handKey(s,t)*max(1,n);n=0;
    }
    if(n)throw 1;
    return p;
}
bool attacked(const Board& p,int x,int s){
    if(!x)return false;
    for(int i=0;i<10;i++){
        int d=dirs[i]*s,y=x-d,v=p.b[y];
        if(!v&&i<8){
            do{y-=d;v=p.b[y];}while(!v);
            if(v!=wall&&v*s>0&&reach[v*s][i]>1)return true;
        }else if(v!=wall&&v*s>0&&reach[v*s][i])return true;
    }
    return false;
}
bool check(const Board& p){return attacked(p,p.king[p.s<0],-p.s);}
Board play(const Board& p,int m){
    Board q=p;
    int a=from(m),x=to(m),s=p.s,t=a<8?s*a:p.b[a],v=p.b[x];
    if(a<8){q.h[s<0][a]--;q.key-=s*handKey(s,a);}
    else{q.b[a]=0;q.key^=pieceKey(a,t);}
    if(v){
        int k=base(abs(v));q.h[s<0][k]++;q.key+=s*handKey(s,k);
    }
    if(abs(t)==8)q.king[s<0]=x;
    if(m&promote)t+=8*s;
    q.b[x]=t;q.s=-s;q.key=~(q.key^pieceKey(x,v)^pieceKey(x,t));
    return q;
}
bool alive(int t,int r){return t>3||r>(t==3?2:1);}
template<class F> bool generate(const Board& p,bool tactical,F emit){
    int s=p.s,pawns=0;
    for(int a=23;a<=119;a++){
        int t=p.b[a]*s;
        if(t<=0||t==wall)continue;
        if(t==1)pawns|=1<<fileOf(a);
        for(int i=0;i<10;i++){
            int d=s*dirs[i],x=a;
            for(int k=reach[t][i];k;k--){
                x+=d;
                int v=p.b[x];
                if(v==wall||v*s>0||abs(v)==8)break;
                int m=a*256+x,r=relative(x,s);
                if(t<8&&t!=5&&(r<=3||relative(a,s)<=3))
                    if(emit(m|promote))return true;
                if((v||!tactical)&&alive(t,r)&&emit(m))return true;
                if(v)break;
            }
        }
    }
    if(!tactical)for(int t=1;t<=7;t++)if(p.h[s<0][t])
        for(int x=23;x<=119;x++)if(!p.b[x]&&alive(t,relative(x,s))
            &&(t!=1||!(pawns>>fileOf(x)&1))&&emit(t*256+x))return true;
    return false;
}
bool valid(const Board& q,int m){
    if(attacked(q,q.king[q.s>0],q.s))return false;
    // 歩の直接王手には合駒がないため再帰中の歩打ちを調べる必要はない。
    if(from(m)==1&&to(m)+11*q.s==q.king[q.s<0])
        return generate(q,false,[&](int e){
            return from(e)>7&&!attacked(play(q,e),q.king[q.s<0]==from(e)?to(e):q.king[q.s<0],-q.s);
        });
    return true;
}
vector<int> legal(const Board& p){
    vector<int> v;
    generate(p,false,[&](int m){if(valid(play(p,m),m))v.push_back(m);return false;});
    return v;
}
int findMove(const Board& p,string word){
    if(word.size()!=4&&(word.size()!=5||word[4]!='+'))return 0;
    auto decode=[](char f,char r){
        return f>='1'&&f<='9'&&r>='a'&&r<='i'?11*(r-'a'+2)+10-(f-'0'):0;
    };
    int a=word[1]=='*'?int(string(names).find(word[0])):decode(word[0],word[1]);
    int x=decode(word[2],word[3]);
    if(a<=0||!x)return 0;
    int m=a*256+x+(word.size()==5?promote:0);
    return generate(p,false,[&](int w){return m==w;})&&valid(play(p,m),m)?m:0;
}
bool declare(const Board& p){
    int s=p.s,c=0,n=0;
    if(!p.king[s<0]||relative(p.king[s<0],s)>3||check(p))return false;
    for(int t=1;t<=7;t++)n+=p.h[s<0][t]*(t>=6?5:1);
    for(int x=23;x<=119;x++){
        int t=p.b[x]*s;
        if(t>0&&t!=wall&&t!=8&&relative(x,s)<=3){c++;n+=base(t)>=6?5:1;}
    }
    return c>=10&&n>=(s>0?28:27);
}
