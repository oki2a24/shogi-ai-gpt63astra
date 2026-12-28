#include "board.hpp"
#include <sstream>
#include <stdexcept>
#include <random>
#include <cctype>
namespace nagi {
Mask step[2][16][81],ray[82][8],gap[81][81],file[9],canDrop[2][8],ring[81];
Key z[32][81],stock[2][8][19];
static bool setup(){
    std::mt19937_64 rand(89435231);
    for(auto& row:z) for(auto& a:row) a=rand()<<1;
    for(auto& s:stock) for(auto& row:s) for(auto& a:row) a=rand()<<1;
    for(int x=0;x<81;x++){
        file[x%9]|=bit(x);
        const int dx[]={0,0,-1,1,-1,1,1,-1},dy[]={-1,1,0,0,-1,1,-1,1};
        for(int i=0;i<8;i++){
            int u=x%9+dx[i],v=x/9+dy[i];
            for(;u>=0&&u<9&&v>=0&&v<9;u+=dx[i],v+=dy[i]){
                int y=9*v+u;
                gap[x][y]=ray[x][i];
                ray[x][i]|=bit(y);
            }
        }
        for(int s:{0,1}){
            int r=rank(s,x);
            for(int k=P;k<=R;k++) if(r>=(k==N?2:k==P||k==L?1:0)) canDrop[s][k]|=bit(x);
            for(int y=0;y<81;y++) if(x!=y){
                int a=abs(x%9-y%9),d=rank(s,y)-r;
                Mask t=bit(y);
                if(a==1&&d==-2) step[s][N][x]|=t;
                if(a>1||abs(d)>1) continue;
                ring[x]|=t;
                for(int k:{K,H,D}) step[s][k][x]|=t;
                if(!a&&d==-1) step[s][P][x]|=t;
                if(d==-1||(a&&d==1)) step[s][S][x]|=t;
                if(!a||d!=1) for(int k:{G,Tok,PL,PN,PS}) step[s][k][x]|=t;
            }
        }
    }
    return true;
}
static const bool ready=setup();

static Mask snipers(const Board& b,int s){
    int x=b.king[s];
    return b.side[s^1]&(((b.type[R]|b.type[D])&rook(x,0))
        |((b.type[B]|b.type[H])&bishop(x,0))|(b.type[L]&ray[x][s]));
}
Mask blockers(const Board& b,int s){
    Mask r=snipers(b,s),out=0;
    while(r){
        Mask line=gap[b.king[s]][pull(r)]&occ(b);
        if(!multi(line)) out|=line;
    }
    return out;
}
void generate(const Board& b,Moves& list,Mask checks,bool tactical,bool compact){
    int s=b.turn,k=b.king[s];
    Mask o=occ(b),us=b.side[s],them=b.side[s^1];
    Mask dest=all^us,except=0;
    Move *p=list.m;
    const bool q=tactical&&!checks;
    Mask kingMoves=ring[k]&dest;
    if(q) kingMoves&=them;
    while(kingMoves){
        int y=pull(kingMoves);
        if(!threats(b,s^1,y,o^bit(k))) *p++=move(k,y);
    }
    if(multi(checks)){list.n=int(p-list.m);return;}
    if(checks) dest&=checks|gap[k][low(checks)];
    Mask pins[81],a=snipers(b,s);
    while(a){
        int x=pull(a);
        Mask line=gap[k][x]&o;
        if((line&us)&&!multi(line)){
            except|=line;
            pins[low(line)]=gap[k][x]|bit(x);
        }
    }
    Mask pawns=b.type[P]&us;
    Mask push=s?pawns<<9:pawns>>9;
    push&=dest;
    if(q) push&=them|zone[s];
    while(push){
        int y=pull(push),x=y+(s?-9:9);
        if((except&bit(x))&&!(pins[x]&bit(y))) continue;
        Move m=move(x,y);
        if(zone[s]&bit(y)){
            *p++=m|Plus;
            if(!rank(s,y)||compact||(q&&!b.sq[y])) continue;
        }
        *p++=m;
    }
    a=us&~(pawns|bit(k));
    while(a){
        int x=pull(a),h=kind(b.sq[x]);
        Mask targets=attacks(s,h,x,o)&dest;
        if(except&bit(x)) targets&=pins[x];
        bool can=h<K&&h!=G;
        Mask promote=can?((zone[s]&bit(x))?all:zone[s]):0;
        if(q) targets&=them|promote;
        while(targets){
            int y=pull(targets);
            Move m=move(x,y);
            if(bit(y)&promote){
                *p++=m|Plus;
                if(!(canDrop[s][h]&bit(y))||(compact&&(h==R||h==B))||(q&&!b.sq[y])) continue;
            }
            *p++=m;
        }
    }
    if(!q){
        Mask empty=dest&~o;
        for(int h=P;h<=R;h++) if(b.hand[s][h]){
            Mask squares=empty&canDrop[s][h];
            if(h==P){
                Mask t=pawns;
                while(t) squares&=~file[pull(t)%9];
                Mask check=squares&step[s^1][P][b.king[s^1]];
                if(check){
                    Board c=b;
                    play(c,put(P,low(check)));
                    Moves replies;
                    generate(c,replies,check);
                    if(!replies.n) squares^=check;
                }
            }
            while(squares) *p++=put(h,pull(squares));
        }
    }
    list.n=int(p-list.m);
}
bool declareWin(const Board& b){
    int s=b.turn;
    Mask camp=b.side[s]&zone[s];
    if(!(camp&bit(b.king[s]))||count(camp)<11||checkers(b)) return false;
    int value=count(camp)-1+4*count(camp&(b.type[R]|b.type[B]|b.type[D]|b.type[H]));
    for(int h=P;h<=R;h++) value+=b.hand[s][h]*(h>=B?5:1);
    return value>=28-s;
}
static std::string square(int x){return {char('9'-x%9),char('a'+x/9)};}
std::string usi(Move m){
    if(!m) return "resign";
    std::string x=drop(m)?std::string(1,glyph[from(m)-81])+"*":square(from(m));
    return x+square(to(m))+((m&Plus)?"+":"");
}
Move legal(const Board& b,const std::string& token){
    Moves list;
    generate(b,list);
    for(int i=0;i<list.n;i++) if(usi(list.m[i])==token) return list.m[i];
    return 0;
}
Board parse(const std::string& sfen){
    Board b;
    std::istringstream in(sfen);
    std::string board,side,hand,extra;
    auto require=[](bool ok){if(!ok) throw std::invalid_argument("SFEN");};
    require(bool(in>>board>>side>>hand>>b.ply)&&!(in>>extra)&&b.ply>=1&&b.ply<=10000000);
    require(side=="b"||side=="w");
    b.hash=b.turn=(side=="w");
    int limits[]={0,18,4,4,4,4,2,2,2},kings[2]{};
    auto decode=[&](unsigned char c,int n){
        int h=int(std::string(glyph).find(char(std::toupper(c))));
        require(h>=P&&h<=K&&(limits[h]-=n)>=0);
        return h;
    };
    int x=0,r=0;
    bool up=false;
    for(unsigned char c:board){
        if(c=='/'){require(!up&&x==9*(r+1)&&++r<9);continue;}
        if(c=='+'){require(!up);up=true;continue;}
        if(c>='1'&&c<='9'){require(!up);x+=c-'0';continue;}
        require(x<9*(r+1));
        int s=!!std::islower(c),h=decode(c,1);
        if(h==K){require(!kings[s]++);b.king[s]=x;}
        require(!up||(h!=G&&h!=K));
        int pc=h+8*up+16*s;
        toggle(b,pc,x);
        b.sq[x++]=pc;
        up=false;
    }
    require(!up&&r==8&&x==81&&kings[0]&&kings[1]);
    int n=0;
    if(hand!="-") for(unsigned char c:hand){
        if(std::isdigit(c)){n=n*10+c-'0';require(n>=1&&n<=18);continue;}
        n=std::max(n,1);
        int s=!!std::islower(c),h=decode(c,n);
        require(h!=K&&!b.hand[s][h]);
        while(n--) b.hash^=stock[s][h][b.hand[s][h]++];
        n=0;
    }
    require(n==0&&!threats(b,b.turn,b.king[b.turn^1],occ(b)));
    return b;
}
}
