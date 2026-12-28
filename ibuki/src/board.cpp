#include "board.hpp"
#include <cctype>
#include <random>
#include <sstream>
namespace ibuki {
Bits step[32][82],ray[8][82],between[82][82],files[9],near[82];
U64 salt[32][82];
namespace {
const std::string codes=" PLNSBRGK";
const bool prepared=[]{
    std::mt19937_64 gen(121880);
    for(auto& row:salt) for(auto& h:row) h=gen()&~U64(1);
    int dx[]={1,0,1,-1,-1,0,-1,1},dy[]={0,1,1,1,0,-1,-1,-1};
    for(int s=0;s<81;s++){
        files[file(s)]|=bit(s);
        for(int d=0;d<8;d++){
            int x=file(s),y=rank(s);
            while(true){
                x+=dx[d]; y+=dy[d];
                if(x<0||x>8||y<0||y>8) break;
                between[s][9*y+x]=ray[d][s];
                ray[d][s]|=bit(9*y+x);
            }
        }
        for(int z=0;z<81;z++){
            if(z==s) continue;
            int x=std::abs(file(z)-file(s)),r=rank(z)-rank(s);
            if(std::max(x,std::abs(r))<=2) near[s]|=bit(z);
            for(int c:{0,16}){
                int y=c?r:-r;
                if(y==2&&x==1) step[c+N][s]|=bit(z);
                if(x>1||std::abs(y)>1) continue;
                step[c+K][s]|=bit(z);
                step[c+Horse][s]|=bit(z);
                step[c+Dragon][s]|=bit(z);
                if(y==1&&!x) step[c+P][s]|=bit(z);
                if(y==1||(x&&y==-1)) step[c+S][s]|=bit(z);
                if(y!=-1||!x)
                    for(int t:{G,Tokin,PL,PN,PS}) step[c+t][s]|=bit(z);
            }
        }
    }
    return true;
}();
}

Board parse(const std::string& s){
    Board p{};
    p.king[0]=p.king[1]=None;
    std::istringstream input(s);
    std::string grid,color,stock,extra;
    int ply;
    auto require=[](bool ok){if(!ok) throw std::invalid_argument("SFEN形式");};
    require(bool(input>>grid>>color>>stock>>ply)&&!(input>>extra)&&ply>0);
    require(color=="b"||color=="w");
    p.key=p.turn=(color=="w");
    int x=0,y=0,remaining[]={0,18,4,4,4,2,2,4,2};
    bool up=false;
    for(unsigned char a:grid){
        if(a=='/'){require(!up&&x==9&&y<8); ++y; x=0;}
        else if(a>='1'&&a<='9'){require(!up);x+=a-'0';require(x<=9);}
        else if(a=='+'){require(!up);up=true;}
        else{
            auto t=codes.find(std::toupper(a));
            require(x<9&&t>=1&&t<=K&&(!up||t<=R)&&--remaining[t]>=0);
            int c=bool(std::islower(a)),z=9*y+x++,code=16*c+t+8*up;
            if(t==K){require(p.king[c]==None);p.king[c]=z;}
            p.sq[z]=code;
            p.side[c]|=bit(z);
            p.type[code&15]|=bit(z);
            p.key+=salt[code][z];
            up=false;
        }
    }
    require(y==8&&x==9&&!up);
    int n=0;
    if(stock!="-") for(unsigned char a:stock){
        if(a>='0'&&a<='9'){
            n=10*n+a-'0'; require(n>=1&&n<=18);
        }else{
            auto t=codes.find(std::toupper(a));
            int c=bool(std::islower(a));
            require(t>=1&&t<=G&&!p.hand[c][t]);
            n=std::max(n,1);
            require((remaining[t]-=n)>=0);
            p.hand[c][t]=n;
            p.key+=n*salt[16*c+t][81];
            n=0;
        }
    }
    require(!n&&(p.king[0]!=None||p.king[1]!=None));
    return p;
}

std::string usi(Move m){
    auto name=[](int s){return std::string{char('9'-file(s)),char('a'+rank(s))};};
    return (drop(m)?std::string{codes[src(m)-81],'*'}:name(src(m)))+name(dst(m))+(plus(m)?"+":"");
}
Move find(const Board& p,const std::string& s){
    Moves list;generate(p,list);
    for(Move m:list) if(usi(m)==s) return m;
    return 0;
}
bool declare(const Board& b){
    int c=b.turn;
    if(!(bit(b.king[c])&camp(c))) return false;
    Bits inside=b.side[c]&camp(c);
    if(count(inside)<11||checkers(b)) return false;
    int points=count(inside)-1+4*count(inside&(b.type[B]|b.type[R]|b.type[Horse]|b.type[Dragon]));
    for(int t=P;t<=G;t++) points+=(t==B||t==R?5:1)*b.hand[c][t];
    return points>=28-c;
}

void legal(const Board& b,Moves& out,Bits check,bool tactical){
    int c=b.turn,k=b.king[c];
    Bits own=b.side[c],enemy=b.side[1-c],occ=own|enemy;
    Bits target=full&~(own|b.type[K]);
    tactical&=!check;
    Bits escape=step[K][k]&target&(tactical?enemy:full);
    while(escape){
        int z=pop(escape);
        if(!attackers(b,1-c,z,occ^bit(k))) out.push(make(k,z));
    }
    if(check){
        if(check&(check-1)) return;
        target&=between[k][first(check)]|check;
    }
    // 玉と敵の走り駒をつなぐ線分ごとに、唯一の遮蔽物の移動先を制限する。
    Bits diagonal=ray[2][k]|ray[3][k]|ray[6][k]|ray[7][k];
    Bits straight=ray[0][k]|ray[1][k]|ray[4][k]|ray[5][k];
    Bits snipers=enemy&((diagonal&(b.type[B]|b.type[Horse]))|
         (straight&(b.type[R]|b.type[Dragon]))|(ray[c?1:5][k]&b.type[L]));
    Bits pinned=0;
    Bits limits[81];
    while(snipers){
        int s=pop(snipers);
        Bits x=between[k][s]&occ;
        if((x&own)&&!(x&(x-1))){
            pinned|=x;
            limits[first(x)]=between[k][s]|bit(s);
        }
    }
    Bits pieces=own&~b.type[K],zone=camp(c);
    // 歩は前進先の占有と成れる段を一度に判定する。ピンの歩だけ通常経路に残す。
    Bits ordinary=pieces&b.type[P]&~pinned;
    pieces^=ordinary;
    Bits push=pawns(c,ordinary)&target;
    Bits upgrade=push&zone;
    int back=c?-9:9;
    // 通常の歩も移動元順に合流させて、同点時の候補順を維持する。
    Bits include=c?(push>>9):(push<<9);
    if(tactical) include&=c?((enemy|zone)>>9):((enemy|zone)<<9);
    pieces|=include;
    while(pieces){
        int a=pop(pieces),t=b.at(a);
        if(t==P&&!(pinned&bit(a))){
            int z=a-back;
            if(upgrade&bit(z)) out.push(make(a,z,true));
            if((!tactical||(enemy&bit(z)))&&rank(z)!=(c?8:0)) out.push(make(a,z));
            continue;
        }
        Bits dest=reach(b.sq[a],a,occ)&target;
        if(pinned&bit(a)) dest&=limits[a];
        if(t<=R){
            Bits prom=dest&((zone&bit(a))?full:zone);
            while(prom) out.push(make(a,pop(prom),true));
            if(t<=N){
                int width=t==N?18:9;
                dest&=c?bit(81-width)-1:~(bit(width)-1);
            }
        }
        if(tactical) dest&=enemy;
        while(dest) out.push(make(a,pop(dest)));
    }
    if(tactical) return;
    Bits empty=target&~occ;
    for(int t=P;t<=G;t++) if(b.hand[c][t]){
        Bits dest=empty;
        if(t<=N){
            int w=t==N?18:9;
            dest&=c?bit(81-w)-1:~(bit(w)-1);
        }
        if(t==P){
            Bits existing=own&b.type[P];
            while(existing) dest&=~files[file(pop(existing))];
            Bits test=dest&step[(1-c)*16+P][b.king[1-c]];
            if(test){
                Board next=play(b,make(81+P,first(test)));
                Moves replies;
                legal(next,replies,test,false);
                if(!replies.n) dest^=test;
            }
        }
        while(dest) out.push(make(81+t,pop(dest)));
    }
}
}
