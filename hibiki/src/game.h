#pragma once
#include <array>
#include <algorithm>
#include <bit>
#include <cstdint>
#include <string>
#include <string_view>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <vector>
namespace hibiki {
using Map=__uint128_t;
using Key=uint64_t;
using Action=uint16_t;
enum Piece{Pawn=1,Lance,Knight,Silver,Bishop,Rook,Gold,King,Horse=13,Dragon=14};
constexpr std::string_view letters=" PLNSBRGK";
constexpr auto start="lnsgkgsnl/1r5b1/ppppppppp/9/9/9/PPPPPPPPP/1B5R1/LNSGKGSNL b - 1";
constexpr Map square(int n){return Map(1)<<n;}
constexpr Map board=square(81)-1;
inline int first(Map m){
    return Key(m)?std::countr_zero(Key(m)):64+std::countr_zero(Key(m>>64));
}
inline int last(Map m){
    return Key(m>>64)?127-std::countl_zero(Key(m>>64)):63-std::countl_zero(Key(m));
}
inline int take(Map& m){
    int x=first(m);
    m&=m-1;
    return x;
}
inline bool plural(Map m){return m&(m-1);}
inline int count(Map m){return std::popcount(Key(m))+std::popcount(Key(m>>64));}
inline int orient(int side,int x){return side?80-x:x;}
inline int origin(Action m){return m&127;}
inline int goal(Action m){return (m>>7)&127;}
inline bool raised(Action m){return (m&0x4000)!=0;}
inline bool placed(Action m){return origin(m)>=81;}
inline Action action(int src,int dst,bool rise=false){return src|(dst<<7)|(rise<<14);}
inline int sq(int f,int r){return f+9*r;}
inline int family(int k){return k>=9&&k<=12?Gold:k;}
inline int major(int k){return (k&7)==Bishop||(k&7)==Rook;}
inline Map jumps[32][81],corridor[8][81],gap[81][81],camp[2],permitted[2][8],freeFiles[512];
inline Key on[32][81],stock[2][8][18];
inline uint8_t distance[81][81];

/// 発生源ごとに短い利きと、一方向の全射線・中間のマスを準備する。
inline void setup(){
    Key seed=87312134;
    auto random=[&](){
        seed=seed*6364136223846793005ULL+1442695040888963407ULL;
        return seed^(seed>>39);
    };
    for(auto& row:on)for(Key& x:row)x=random();
    for(auto& h:stock)for(auto& row:h)for(Key& x:row)x=random();
    constexpr int dx[]={0,0,1,-1,1,-1,-1,1};
    constexpr int dy[]={1,-1,0,0,1,-1,1,-1};
    for(int i=0;i<81;i++){
        int file=i%9,row=i/9;
        for(int mask=0;mask<512;mask++)
            if(!(mask&(1<<file)))freeFiles[mask]|=square(i);
        for(int d=0;d<8;d++){
            int f=file+dx[d],r=row+dy[d];
            while(unsigned(f)<9&&unsigned(r)<9){
                int j=sq(f,r);
                gap[i][j]=corridor[d][i];
                corridor[d][i]|=square(j);
                f+=dx[d];r+=dy[d];
            }
        }
        for(int side=0;side<2;side++){
            int y=orient(side,i)/9;
            if(y<=2)camp[side]|=square(i);
            for(int k=1;k<=Gold;k++){
                int limit=k==Knight?2:int(k<=Lance);
                if(y>=limit)permitted[side][k]|=square(i);
            }
            auto steps=jumps+side*16;
            for(int j=0;j<81;j++){
                int a=abs(j%9-file),b=(row-j/9)*(side?-1:1);
                distance[i][j]=std::max(a,abs(b));
                if(a==1&&b==2)steps[Knight][i]|=square(j);
                if(distance[i][j]!=1)continue;
                steps[King][i]|=square(j);
                if(!a&&b==1)steps[Pawn][i]|=square(j);
                if(b==1||(a==1&&b==-1))steps[Silver][i]|=square(j);
                if(b>=0||!a)steps[Gold][i]|=square(j);
            }
            for(int k=9;k<=12;k++)steps[k][i]=steps[Gold][i];
            steps[Horse][i]=steps[Dragon][i]=steps[King][i];
        }
    }
}
template<int dir> inline Map beam(int i,Map occ){
    Map ray=corridor[dir][i],block=occ&ray;
    if(!block)return ray;
    int obstacle=(dir&1)?last(block):first(block);
    return ray^corridor[dir][obstacle];
}
inline Map axes(int i,Map o){return beam<0>(i,o)|beam<1>(i,o)|beam<2>(i,o)|beam<3>(i,o);}
inline Map slants(int i,Map o){return beam<4>(i,o)|beam<5>(i,o)|beam<6>(i,o)|beam<7>(i,o);}
inline Map reach(int piece,int i,Map occ){
    int k=piece&15;
    if(k==Lance)return piece<16?beam<1>(i,occ):beam<0>(i,occ);
    Map result=jumps[piece][i];
    if((k&7)==Bishop)return result|slants(i,occ);
    if((k&7)==Rook)return result|axes(i,occ);
    return result;
}
/// 両陣営の駒集合と移動特性別の集合を重ねて使う。角と馬、飛と龍は各々同じ射線を持つ。
struct State{
    Map army[2],groups[9];
    Key hash,pawnHash;
    uint8_t at[81],pocket[2][8],king[2],side;
    uint16_t columns[2];
};
inline Map occupied(const State& s){return s.army[0]|s.army[1];}
inline int pieceAfter(const State& s,Action m){
    return placed(m)?origin(m)-80:(s.at[origin(m)]&15)+8*raised(m);
}
inline void invert(State& s,int u,int i){
    int color=u>>4,k=u&15;
    Map mask=square(i);
    s.army[color]^=mask;
    s.hash^=on[u][i];
    if(k==King)s.king[color]=i;
    if(k==Pawn){
        s.pawnHash^=on[u][i];
        s.columns[color]^=1<<(i%9);
    }
    if(k>=Horse){
        s.groups[King]^=mask;
        k-=8;
    }
    s.groups[family(k)]^=mask;
}
inline State play(const State& s,Action m){
    State child=s;
    int from=origin(m),to=goal(m),c=s.side;
    int nextPiece=pieceAfter(s,m)+16*c;
    if(placed(m)){
        int k=from-80;
        child.hash^=stock[c][k][--child.pocket[c][k]];
    }else{
        invert(child,s.at[from],from);
        child.at[from]=0;
        int captured=s.at[to];
        if(captured){
            invert(child,captured,to);
            int k=captured&7;
            child.hash^=stock[c][k][child.pocket[c][k]++];
        }
    }
    child.at[to]=nextPiece;
    invert(child,nextPiece,to);
    child.side=1-c;
    child.hash^=0x5a52297a8302f9d1ULL;
    return child;
}
inline Map sources(const State& s,int color,int target,Map occ){
    auto r=jumps+(1-color)*16;
    auto b=s.groups;
    Map a=(b[Pawn]&r[Pawn][target])|(b[Knight]&r[Knight][target])
        |(b[Silver]&r[Silver][target])|(b[Gold]&r[Gold][target])|(b[King]&r[King][target]);
    a|=slants(target,occ)&b[Bishop];
    a|=axes(target,occ)&b[Rook];
    a|=b[Lance]&(color?beam<1>(target,occ):beam<0>(target,occ));
    return a&s.army[color]&occ;
}
inline Map checkers(const State& s){
    return sources(s,1-s.side,s.king[s.side],occupied(s));
}
/// 王の射線上で唯一の遮蔽になる駒。開き王手判定でも用いる。
inline Map screens(const State& s,int color){
    int j=s.king[color];
    Map danger=(slants(j,0)&s.groups[Bishop])|(axes(j,0)&s.groups[Rook])
               |(corridor[color?0:1][j]&s.groups[Lance]);
    danger&=s.army[color^1];
    Map blockers=0;
    while(danger){
        Map path=gap[j][take(danger)]&occupied(s);
        if(!plural(path))blockers|=path;
    }
    return blockers;
}
inline bool win(const State& s){
    int c=s.side;
    Map inside=camp[c]&s.army[c];
    if(!(inside&square(s.king[c]))||count(inside)<11||checkers(s))return false;
    int points=count(inside)-1+4*count(inside&(s.groups[Bishop]|s.groups[Rook]));
    for(int k=Pawn;k<=Gold;k++)points+=s.pocket[c][k]*(major(k)?5:1);
    return points>=28-c;
}
/// 合法手列。探索時のみ不成の省略を選択できる。
struct List{int size=0;Action items[640];};
inline void list(const State& s,List& out,bool tactical=false,bool prune=false,Map check=~Map(0)){
    if(check==~Map(0))check=checkers(s);
    int c=s.side,e=1-c,j=s.king[c];
    Map occ=occupied(s),enemy=s.army[e],avoid=s.army[c]|square(s.king[e]);
    Map legal=board&~avoid;
    if(check)tactical=false;
    Map kingMoves=jumps[King][j]&legal;
    if(tactical)kingMoves&=enemy;
    while(kingMoves){
        int t=take(kingMoves);
        if(!sources(s,e,t,occ^square(j)))out.items[out.size++]=action(j,t);
    }
    if(plural(check))return;
    Map pins=screens(s,c);
    if(check)legal&=check|gap[j][first(check)];
    Map men=s.army[c]^square(j);
    Map pawns=men&s.groups[Pawn]&~pins;
    men^=pawns;
    Map pawnTargets=(c?pawns<<9:pawns>>9)&legal;
    Map pawnRise=pawnTargets&camp[c];
    if(prune&&!check)pawnTargets^=pawnRise;
    while(pawnRise){
        int t=take(pawnRise);
        out.items[out.size++]=action(t+(c?-9:9),t,true);
    }
    pawnTargets&=permitted[c][Pawn];
    if(tactical)pawnTargets&=enemy;
    while(pawnTargets){
        int t=take(pawnTargets);
        out.items[out.size++]=action(t+(c?-9:9),t);
    }
    while(men){
        int i=take(men),u=s.at[i],k=u&15;
        Map dest=reach(u,i,occ)&legal;
        bool inCamp=camp[c]&square(i);
        if(tactical)dest&=enemy|(k<=Rook?(inCamp?board:camp[c]):0);
        while(dest){
            int t=take(dest);
            if((pins&square(i))&&(sources(s,e,j,(occ^square(i))|square(t))&~square(t)))continue;
            if(k<=Rook&&(inCamp||(camp[c]&square(t)))){
                out.items[out.size++]=action(i,t,true);
                if(prune&&!check&&(major(k)||k==Pawn))continue;
                if(!(permitted[c][k]&square(t)))continue;
            }
            if(!tactical||s.at[t])out.items[out.size++]=action(i,t);
        }
    }
    if(tactical)return;
    Map vacant=legal&~occ;
    for(int k=Pawn;k<=Gold;k++)if(s.pocket[c][k]){
        Map drops=vacant&permitted[c][k];
        if(k==Pawn){
            drops&=freeFiles[s.columns[c]];
            Map head=drops&jumps[16*e+Pawn][s.king[e]];
            if(head){
                List escape;
                list(play(s,action(81,first(head))),escape);
                if(!escape.size)drops^=head;
            }
        }
        while(drops)out.items[out.size++]=action(80+k,take(drops));
    }
}
inline std::string cellName(int i){return {char('1'+i%9),char('a'+i/9)};}
inline std::string notation(Action m){
    if(!m)return "resign";
    std::string text=placed(m)?std::string{letters[origin(m)-80],'*'}:cellName(origin(m));
    text+=cellName(goal(m));
    if(raised(m))text+='+';
    return text;
}
inline Action translate(std::string_view w){
    if(w.size()!=4&&(w.size()!=5||w[4]!='+'))return 0;
    auto read=[&](int n){
        int f=w[n]-'1',r=w[n+1]-'a';
        return unsigned(f)<9&&unsigned(r)<9?sq(f,r):-1;
    };
    int a=read(0),b=read(2);
    if(w[1]=='*'&&w.size()==4){
        size_t type=letters.find(w[0]);
        if(type>0&&type<=Gold)a=int(type)+80;
    }
    if(a<0||b<0)return 0;
    return action(a,b,w.size()==5);
}
inline Action legalMove(const State& s,std::string_view name){
    Action a=translate(name);
    if(!a)return 0;
    List moves;list(s,moves);
    return std::find(moves.items,moves.items+moves.size,a)!=moves.items+moves.size?a:0;
}
inline State decode(const std::string& sfen){
    State s{};
    std::istringstream line(sfen);
    std::string grid,side,reserve,extra;
    auto require=[](bool b){if(!b)throw std::invalid_argument("SFEN");};
    int step;
    require(bool(line>>grid>>side>>reserve>>step)&&step>=1&&!(line>>extra));
    require(side=="b"||side=="w");
    s.side=side=="w";
    if(s.side)s.hash=0x5a52297a8302f9d1ULL;
    int stockLeft[]={0,18,4,4,4,2,2,4,2};
    bool kingFound[2]={};
    auto typeOf=[&](unsigned char ch){
        auto type=letters.find(char(std::toupper(ch)));
        require(type>=Pawn&&type<=King);
        return int(type);
    };
    bool promote=false;
    int file=8,rank=0;
    for(char a:grid){
        if(a=='+'){require(!promote);promote=true;continue;}
        if(a=='/'){require(!promote&&file==-1&&rank<8);rank++;file=8;continue;}
        if(a>='1'&&a<='9'){require(!promote);file-=a-'0';require(file>=-1);continue;}
        int c=a>='a',k=typeOf(a),i=sq(file,rank);
        require(file>=0&&(!promote||k<=Rook)&&--stockLeft[k]>=0);
        if(k==King){require(!kingFound[c]);kingFound[c]=true;}
        else if(!promote){
            require(permitted[c][k]&square(i));
            if(k==Pawn)require(!(s.columns[c]&(1<<file)));
        }
        int u=c*16+k+8*promote;
        s.at[i]=u;invert(s,u,i);
        --file;promote=false;
    }
    require(file==-1&&rank==8&&!promote&&kingFound[0]&&kingFound[1]);
    int n=0;
    if(reserve!="-")for(char a:reserve){
        if(a>='0'&&a<='9'){
            n=n*10+a-'0';require(n>0&&n<=18);continue;
        }
        int c=a>='a',k=typeOf(a);
        n=std::max(n,1);
        require(k<=Gold&&s.pocket[c][k]==0&&stockLeft[k]>=n);
        stockLeft[k]-=n;
        s.pocket[c][k]=n;
        while(n)s.hash^=stock[c][k][--n];
    }
    require(!n&&!sources(s,s.side,s.king[1-s.side],occupied(s)));
    return s;
}
}
