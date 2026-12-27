#include "position.h"
#include <algorithm>
#include <array>
#include <sstream>
#include <charconv>

namespace hayate {
namespace {
constexpr std::string_view symbols=" PLNSGBRK";
constexpr int inventory[]={0,18,4,4,4,4,2,2,2};
constexpr auto hash=[]{
    std::array<std::array<uint64_t,32>,82> tab{};
    uint64_t v=0x43414c4d20261227ULL;
    for(auto& row:tab)for(auto& x:row){
        v+=0x9e3779b97f4a7c15ULL;
        auto a=(v^(v>>30))*0xbf58476d1ce4e5b9ULL;
        a=(a^(a>>27))*0x94d049bb133111ebULL;
        x=(a^(a>>31))&~1ULL;
    }
    return tab;
}();
int decode(char ch){
    bool white=ch>='a'&&ch<='z';
    auto i=symbols.find(white?ch-32:ch);
    return i==symbols.npos||!i ? 0 : man(int(i),white);
}
char letter(int pc){return symbols[base(pc)]+32*color(pc);}
inline void put(Position& p,int at,int pc){
    p.cell[at]=pc;
    p.side[color(pc)]|=one(at);
    p.units[type(pc)]|=one(at);
    if(type(pc)==K)p.king[color(pc)]=at;
    p.id+=hash[at][pc];
}
inline void lift(Position& p,int at,int pc){
    p.cell[at]=0;
    p.side[color(pc)]^=one(at);
    p.units[type(pc)]^=one(at);
    p.id-=hash[at][pc];
}
inline void stock(Position& p,int side,int t,int n){
    p.hand[side][t]+=n;
    p.id+=hash[81][man(t,side)]*n;
}
}

bool parse(Position& out,std::string_view text){
    std::istringstream in{std::string(text)};
    std::string board,side,hand,num,extra;
    if(!(in>>board>>side>>hand>>num)||in>>extra)return false;
    if(side!="b"&&side!="w")return false;
    unsigned value;
    auto end=num.data()+num.size();
    auto read=std::from_chars(num.data(),end,value);
    if(read.ptr!=end||read.ec!=std::errc())return false;
    Position p;
    p.id=p.turn=side=="w";
    int taken[9]{};
    int x=8,y=0;
    bool plus=false;
    for(char c:board){
        if(c=='/'&&!plus){
            if(x!=-1||++y>8)return false;
            x=8;
        }else if(c>='1'&&c<='9'&&!plus){
            x-=c-'0';
            if(x< -1)return false;
        }else if(c=='+'&&!plus)plus=true;
        else {
            int pc=decode(c),t=type(pc);
            if(!pc||x<0||++taken[t]>inventory[t])return false;
            if(plus&&(t==G||t==K))return false;
            if(t==K&&p.king[color(pc)]!=None)return false;
            put(p,y*9+x--,pc+8*plus);
            plus=false;
        }
    }
    if(plus||x!=-1||y!=8||!taken[K])return false;
    if(hand!="-"){
        int n=0;
        for(char c:hand){
            if(c>='0'&&c<='9'){
                n=10*n+(c-'0');
                if(!n||n>18)return false;
                continue;
            }
            int pc=decode(c),t=type(pc);
            if(!pc||t==K||p.hand[color(pc)][t])return false;
            n=std::max(1,n);
            if((taken[t]+=n)>inventory[t])return false;
            stock(p,color(pc),t,n);
            n=0;
        }
        if(n)return false;
    }
    out=p;
    return true;
}

std::string sfen(const Position& p){
    std::string text;
    for(int y=0;y<9;y++){
        if(y)text+='/';
        int empty=0;
        for(int x=8;x>=0;x--){
            int pc=p.cell[9*y+x];
            if(!pc){++empty;continue;}
            if(empty)text+=char('0'+empty);
            empty=0;
            if(type(pc)>K)text+='+';
            text+=letter(pc);
        }
        if(empty)text+=char('0'+empty);
    }
    text+=p.turn?" w ":" b ";
    for(int side=0;side<2;side++)for(int t=R;t>=P;t--){
        int n=p.hand[side][t];
        if(n>1)text+=std::to_string(n);
        if(n)text+=letter(man(t,side));
    }
    if(text.back()==' ')text+='-';
    return text+" 1";
}

std::string name(Move m){
    if(!m)return "resign";
    std::string text;
    auto coord=[&](int i){text+=char('1'+i%9);text+=char('a'+i/9);};
    if(drop(m)){text+=symbols[from(m)-80];text+='*';}
    else coord(from(m));
    coord(to(m));
    if(up(m))text+='+';
    return text;
}

bool Moves::contains(Move m) const {return std::find(begin(),end(),m)!=end();}
Move findMove(const Position& p,std::string_view text){
    if(text.size()!=4 && !(text.size()==5&&text[4]=='+'))return 0;
    auto square=[](char file,char rank){
        if(file<'1'||file>'9'||rank<'a'||rank>'i')return -1;
        return (rank-'a')*9+file-'1';
    };
    int a=square(text[0],text[1]),b=square(text[2],text[3]);
    if(text[1]=='*'){
        int t=decode(text[0]);
        if(t<P||t>R||text.size()!=4)return 0;
        a=80+t;
    }
    if(a<0||b<0)return 0;
    Move m=move(a,b,text.size()==5);
    Moves moves;
    generate(p,moves);
    return moves.contains(m)?m:0;
}

void play(Position& p,Move m){
    int target=to(m),pc=p.cell[target],who=p.turn;
    if(pc){
        lift(p,target,pc);
        stock(p,who,base(pc),1);
    }
    if(drop(m)){
        int t=from(m)-80;
        stock(p,who,t,-1);
        put(p,target,man(t,who));
    }else{
        int moving=p.cell[from(m)];
        lift(p,from(m),moving);
        put(p,target,moving+8*up(m));
    }
    p.id^=1;
    p.turn^=1;
}

namespace {
constexpr Set sq(int x,int y){
    return unsigned(x)<9&&unsigned(y)<9 ? one(9*y+x) : 0;
}
// 偶数方向は番号が小さくなり、下位ビットを反転した方向が反対側。
constexpr auto table=[]{
    struct Map {
        Set step[32][81], rays[81][8], file[9],orth[81],diag[81];
    } tab{};
    constexpr int dx[]={0,0,-1,1,-1,1,1,-1};
    constexpr int dy[]={-1,1,0,0,-1,1,-1,1};
    for(int i=0;i<81;i++){
        int x=i%9,y=i/9;
        tab.file[x]|=one(i);
        for(int d=0;d<8;d++){
            for(int k=1;k<9;k++)tab.rays[i][d]|=sq(x+k*dx[d],y+k*dy[d]);
            (d<4?tab.orth[i]:tab.diag[i])|=tab.rays[i][d];
        }
        for(int side:{0,1}){
            int u=side?1:-1;
            auto add=[&](int t,Set b){tab.step[man(t,side)][i]=b;};
            Set head=sq(x,y+u),front=sq(x+1,y+u)|sq(x-1,y+u);
            Set corners=front|sq(x+1,y-u)|sq(x-1,y-u);
            Set cross=head|sq(x,y-u)|sq(x+1,y)|sq(x-1,y);
            add(P,head);
            add(N,sq(x+1,y+2*u)|sq(x-1,y+2*u));
            add(S,head|corners);
            for(int t:{G,PP,PL,PN,PS})add(t,cross|front);
            add(K,cross|corners);
            add(H,cross);
            add(D,corners);
        }
    }
    return tab;
}();

inline int nearest(Set b,int d){
    if(d&1)return first(b);
    uint64_t hi=b>>64;
    return hi ? 127-std::countl_zero(hi) : 63-std::countl_zero(uint64_t(b));
}
inline Set ray(int at,int d,Set occ){
    Set line=table.rays[at][d],b=line&occ;
    return b?line^table.rays[nearest(b,d)][d]:line;
}
inline Set slide(int at,int d,Set occ){
    return ray(at,d,occ)|ray(at,d+1,occ)|ray(at,d+2,occ)|ray(at,d+3,occ);
}
inline Set line(int at,int target){
    for(int d=0;d<8;d++)if(table.rays[at][d]&one(target))return table.rays[at][d];
    return 0;
}
inline Set between(int a,int b){
    return line(a,b)&line(b,a);
}

Set blockers(const Position& p,int king,int by){
    if(king==None)return 0;
    auto& u=p.units;
    Set sliders=((u[R]|u[D])&table.orth[king])|((u[B]|u[H])&table.diag[king])
                |(u[L]&table.rays[king][1-by]);
    sliders&=p.side[by];
    Set result=0;
    while(sliders){
        int j=take(sliders);
        Set mask=between(king,j)&p.occ();
        if(!(mask&(mask-1)))result|=mask;
    }
    return result;
}

constexpr Set last[]={one(9)-1,Full^(one(72)-1)};
constexpr Set lastTwo[]={one(18)-1,Full^(one(63)-1)};
}

Set attack(int pc,int s,Set occ){
    Set step=table.step[pc][s];
    switch(type(pc)){
        case L:return ray(s,color(pc),occ);
        case H: case B:return slide(s,4,occ)|step;
        case D: case R:return slide(s,0,occ)|step;
        default:return step;
    }
}

Set attackers(const Position& p,int s,int side,Set occ){
    if(s==None)return 0;
    auto& u=p.units;
    int rev=side^1;
    Set army=p.side[side]&occ;
    Set shortRange=(table.step[man(P,rev)][s]&u[P])|(table.step[man(N,rev)][s]&u[N])
        |(table.step[man(S,rev)][s]&u[S])
        |(table.step[man(G,rev)][s]&(u[G]|u[PP]|u[PL]|u[PN]|u[PS]))
        |(table.step[K][s]&(u[K]|u[D]|u[H]));
    Set straight=army&table.orth[s]&(u[R]|u[D]|(u[L]&table.rays[s][rev]));
    Set diagonal=army&table.diag[s]&(u[B]|u[H]);
    Set result=army&shortRange;
    if(straight)result|=slide(s,0,occ)&straight;
    if(diagonal)result|=slide(s,4,occ)&diagonal;
    return result;
}

namespace {
bool pawnMate(const Position& p,Move m){
    Position next=p;
    play(next,m);
    Moves answers;
    generate(next,answers);
    return !answers.n;
}

// 王手中は玉の移動、王手駒を取る手、合駒だけが合法。両王手なら玉だけを動かす。
template<Mode mode>
void list(const Position& p,Moves& out,Set legalTargets){
    int us=p.turn,them=1-us,king=p.king[us],other=p.king[them];
    Set own=p.side[us],their=p.side[them],occ=p.occ();
    Set pin=blockers(p,king,them)&own;
    Set uncover=mode==Checks?blockers(p,other,us)&own:0;
    Set pieces=own;
    while(pieces){
        int a=take(pieces),pc=p.cell[a],t=type(pc);
        Set m=attack(pc,a,occ)&~(own|p.units[K]);
        if(t!=K)m&=legalTargets;
        if(!m)continue;
        if(one(a)&pin)m&=line(king,a);
        Set pro=0;
        if(t<G||t==B||t==R)pro=(Camp[us]&one(a))?m:m&Camp[us];
        if(t==N)m&=~lastTwo[us];
        if(t<=L)m&=~last[us];
        if constexpr(mode==Tactics)m&=their;
        if constexpr(mode==Checks){
            Set reveal=uncover&one(a)?~line(other,a):0;
            Set vacant=occ^one(a);
            m&=reveal|attack(man(t,them),other,vacant);
            if(pro)pro&=reveal|attack(man(t+8,them),other,vacant);
        }
        while(pro)out.data[out.n++]=move(a,take(pro),true);
        while(m){
            int b=take(m);
            if(t==K&&attackers(p,b,them,occ^one(a)))continue;
            out.data[out.n++]=move(a,b);
        }
    }
    if constexpr(mode==Tactics)return;
    Set free=legalTargets&~occ;
    if(!free)return;
    for(int kind:{G,R,B,S,N,L,P}){
        if(!p.hand[us][kind])continue;
        Set targets=free;
        if(kind<=L)targets&=~last[us];
        if(kind==N)targets&=~lastTwo[us];
        if constexpr(mode==Checks)targets&=attack(man(kind,them),other,occ);
        if(kind==P){
            Set pawns=p.pieces(us,P);
            while(pawns)targets&=~table.file[take(pawns)%9];
            // 歩の王手は玉頭だけ。合駒がないため再帰は一段で終わる。
            if(other!=None){
                Set head=targets&table.step[man(P,them)][other];
                if(head&&pawnMate(p,move(80+P,first(head))))targets^=head;
            }
        }
        while(targets)out.data[out.n++]=move(80+kind,take(targets));
    }
}
}

void generate(const Position& p,Moves& out,Mode mode){
    out.n=0;
    if(mode==Checks&&p.king[1-p.turn]==None)return;
    int k=p.king[p.turn];
    Set checks=attackers(p,k,1-p.turn,p.occ());
    Set targets=Full;
    if(checks){
        int a=take(checks);
        targets=checks?0:one(a)|between(k,a);
        if(mode==Tactics)mode=All;
    }
    if(mode==Tactics)list<Tactics>(p,out,targets);
    else if(mode==Checks)list<Checks>(p,out,targets);
    else list<All>(p,out,targets);
}

bool declareWin(const Position& p){
    int us=p.turn;
    if(!(one(p.king[us])&Camp[us])||inCheck(p))return false;
    Set zone=p.side[us]&Camp[us]&~p.units[K];
    int pts=count(zone);
    if(pts<10)return false;
    pts+=4*count(zone&(p.units[R]|p.units[D]|p.units[B]|p.units[H]));
    for(int t=P;t<=R;t++)pts+=p.hand[us][t]*(t>=B?5:1);
    return pts>=28-us;
}
}
