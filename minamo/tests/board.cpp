#include "core.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <random>

namespace {
using namespace minamo;

#define REQUIRE(expr) do { if (!(expr)) { \
    std::cerr << __FILE__ << ':' << __LINE__ << " 条件不成立 " << #expr << '\n'; \
    std::exit(1); \
} } while (false)

State position(std::string_view sfen) {
    State s;
    REQUIRE(load(sfen,s));
    return s;
}

void readBoard() {
    // why: 9一と1九の取り違え、成駒と持駒の読み落としを検出する。
    State s=position("+r3k4/9/9/9/9/9/9/9/8K w B10P2s 128");
    REQUIRE(s.turn==White && s.king[0]==80 && s.king[1]==4);
    REQUIRE(s.sq[0]==piece(White,Dragon) && s.type[Dragon]==bit(0));
    REQUIRE(s.side[Black]==bit(80) && s.side[White]==(bit(0)|bit(4)));
    REQUIRE(s.stock[0][Pawn]==10 && s.stock[0][Bishop]==1 && s.stock[1][Silver]==2);
    REQUIRE(position("4k4/9/9/9/9/9/9/9/9 b - 1").king[Black]==None);
    REQUIRE((s.key ^ 1)==position("+r3k4/9/9/9/9/9/9/9/8K b B10P2s 7").key);
}

void rejectInvalid() {
    // why: 不正な外部入力が盤外参照や既存の局面の部分更新を招かないようにする。
    State s=position(Initial);
    for (auto bad : {"","9/9/9/9/9/9/9/9/8 b - 1","9/9/9/9/9/9/9/9/9K b - 1",
                     "9/9/9/9/9/9/9/9/9/K8 b - 1","9/9/9/9/9/9/9/9/+K8 b - 1",
                     "9/9/9/9/9/9/9/9/KK7 b - 1","9/9/9/9/9/9/9/9/K8 x - 1",
                     "9/9/9/9/9/9/9/9/K8 b 9999999999999999P 1",
                     "9/9/9/9/9/9/9/9/K8 b K 1","9/9/9/9/9/9/9/9/K8 b 3 1",
                     "9/9/9/9/9/9/9/9/K8 b - -1","9/9/9/9/9/9/9/9/K8 b - 1 X"}) {
        REQUIRE(!load(bad,s));
        REQUIRE(s.key==position(Initial).key && s.king[Black]==76);
    }
}

void checkMoveText() {
    // why: 盤上の着手、成り、後手の駒打ちをすべて先手から見たUSI表記にする。
    REQUIRE(notation(encode(56,47))=="7g7f");
    REQUIRE(notation(encode(64,16,true))=="8h2b+");
    REQUIRE(notation(encode(80+Knight,80))=="N*1i");
}

void compare(const State& s,std::string_view sfen) {
    auto expected=position(sfen);
    REQUIRE(s.turn==expected.turn && s.key==expected.key);
    for (int i=0;i<81;i++) REQUIRE(s.sq[i]==expected.sq[i]);
    for (int i=0;i<15;i++) REQUIRE(s.type[i]==expected.type[i]);
    for (int c=0;c<2;c++) {
        REQUIRE(s.side[c]==expected.side[c] && s.king[c]==expected.king[c]);
        for (int t=1;t<=Gold;t++) REQUIRE(s.stock[c][t]==expected.stock[c][t]);
    }
}

void updatePosition() {
    // why: 成駒の捕獲、玉移動、駒打ちのたびに盤面と反復判定用のキーを同期させる。
    auto s=position("8k/9/2+p6/3B5/9/9/9/9/K8 b P 1");
    apply(s,encode(30,20,true));
    compare(s,"8k/9/2+B6/9/9/9/9/9/K8 w 2P 2");
    apply(s,encode(8,17));
    compare(s,"9/8k/2+B6/9/9/9/9/9/K8 b 2P 3");
    apply(s,encode(80+Pawn,36));
    compare(s,"9/8k/2+B6/9/P8/9/9/9/K8 w P 4");
}

bool contains(const State& s,std::string_view text,Gen mode=Gen::All) {
    List moves;
    legal(s,moves,mode);
    for (Move m:moves) if (notation(m)==text) return true;
    return false;
}

void checkAttacks() {
    // why: 端にいる駒の利き、香車の向き、遮蔽物の直前と直後を区別する。
    REQUIRE(attacks(piece(Black,Knight),18,0)==bit(1));
    REQUIRE(attacks(piece(White,Lance),62,bit(71))==bit(71));
    REQUIRE(attacks(piece(Black,Silver),80,0)==(bit(70)|bit(71)));
    auto s=position("4r4/9/9/4P4/9/9/9/9/4K4 b - 1");
    REQUIRE(!checked(s) && attacked(s,31,White));
    REQUIRE(!attacked(s,40,White));
    REQUIRE(attackers(s,40,White,s.occupied()^bit(31))==bit(4));
    REQUIRE(attackers(s,31,White,s.occupied()^bit(4))==0);
    REQUIRE(checked(position("4r4/9/9/9/9/9/9/9/4K4 b - 1")));
}

void checkPawnDrops() {
    // why: 打ち歩詰めと逃げ道のある王手を区別し、と金がある筋には歩を許す。
    REQUIRE(!contains(position("3lkl3/9/4G4/9/9/9/9/9/9 b P 1"),"P*5b"));
    REQUIRE(contains(position("3lk4/9/4G4/9/9/9/9/9/9 b P 1"),"P*5b",Gen::Checks));
    auto s=position("4k4/9/9/9/3+PP4/9/9/9/9 b PNL 1");
    REQUIRE(!contains(s,"P*5d") && contains(s,"P*6d"));
    REQUIRE(!contains(s,"L*9a") && !contains(s,"N*9b") && contains(s,"N*9c"));
}

void checkModes() {
    // why: 開き王手、強制成り、王手回避の合駒と自玉をさらす手を判別する。
    auto s=position("4k4/P8/4S4/9/4R4/9/9/9/K8 b - 1");
    REQUIRE(contains(s,"5c4d",Gen::Checks) && !contains(s,"5c5b",Gen::Tactical));
    REQUIRE(!contains(s,"9b9a") && contains(s,"9b9a+",Gen::Tactical));
    auto pin=position("4r4/9/9/9/4G4/9/9/9/4K4 b - 1");
    REQUIRE(!contains(pin,"5e4e") && contains(pin,"5e5d"));
    auto evasion=position("4r4/9/9/9/9/9/9/9/4K4 b G 1");
    REQUIRE(contains(evasion,"G*5e",Gen::Tactical) && !contains(evasion,"G*6e"));
}

void checkDeclaration() {
    // why: 入玉宣言の先後別の点数、敵陣の駒数、王手の有無を境界で確認する。
    REQUIRE(canDeclare(position("RBRBK4/4GSSLL/4P4/9/9/9/9/9/7k1 b 2P 1")));
    REQUIRE(!canDeclare(position("RBRBK4/4GSSLL/4P4/9/9/9/9/9/7k1 b P 1")));
    REQUIRE(!canDeclare(position("RBRBK4/4GSSLL/9/4P4/9/9/9/9/7k1 b 3P 1")));
    REQUIRE(!canDeclare(position("RBRBK4/3sGSSLL/4P4/9/9/9/9/9/7k1 b 2P 1")));
    REQUIRE(canDeclare(position("7K1/9/9/9/9/9/4p4/4gssll/rbrbk4 w p 1")));
}

// 実装と独立に、81マスの配列と座標差だけを使って動けるか調べる。
bool reaches(const State& s,int a,int b) {
    if (a==b || !s.sq[a]) return false;
    int pc=s.sq[a],dx=b%9-a%9,dy=b/9-a/9;
    int x=std::abs(dx),y=std::abs(dy);
    int forward=owner(pc)==Black ? -dy : dy;
    switch (kind(pc)) {
    case Pawn: return !x && forward==1;
    case Knight: return x==1 && forward==2;
    case Silver: return (x==1 && y==1) || (!x && forward==1);
    case Gold: case Tokin: case ProLance: case ProKnight: case ProSilver:
        return x+y==1 || (x==1 && forward==1);
    case King: return x<=1 && y<=1;
    case Lance:
        if (x || forward<=0) return false;
        break;
    case Horse: if (x+y==1) return true; [[fallthrough]];
    case Bishop:
        if (x!=y) return false;
        break;
    case Dragon: if (x==1 && y==1) return true; [[fallthrough]];
    case Rook:
        if (x && y) return false;
        break;
    default: return false;
    }
    int stride=(dx>0)-(dx<0)+9*((dy>0)-(dy<0));
    for (int i=a+stride;i!=b;i+=stride) if (s.sq[i]) return false;
    return true;
}

bool inDanger(const State& s,int side) {
    if (s.king[side]==None) return false;
    for (int a=0;a<81;a++)
        if (owner(s.sq[a])!=side && reaches(s,a,s.king[side])) return true;
    return false;
}

using Moves=std::vector<Move>;
Moves enumerate(const State& s,Gen mode,bool allowDrops=true) {
    int us=s.turn,them=1-us;
    bool allEvasions=inDanger(s,us);
    Moves result;
    auto consider=[&](int a,int b,bool up=false) {
        // この照合では盤面配列と玉位置だけを更新する。歩の王手には合駒がない。
        State next=s;
        next.turn=them;
        if (a<81) {
            next.sq[b]=s.sq[a]+(up ? 8 : 0);
            next.sq[a]=0;
            if (a==s.king[us]) next.king[us]=b;
        } else next.sq[b]=piece(us,a-80);
        if (inDanger(next,us)) return;
        if (mode==Gen::Tactical && !allEvasions && !up && !s.sq[b]) return;
        if (mode==Gen::Checks && !inDanger(next,them)) return;
        if (a==80+Pawn && inDanger(next,them) && enumerate(next,Gen::All,false).empty()) return;
        result.push_back(encode(a,b,up));
    };
    auto distance=[&](int i) { return us==Black ? i/9 : 8-i/9; };
    for (int b=0;b<81;b++) {
        if (s.sq[b] && (owner(s.sq[b])==us || kind(s.sq[b])==King)) continue;
        auto legalRank=[&](int t) {
            if (t==Pawn || t==Lance) return distance(b)>0;
            return t!=Knight || distance(b)>1;
        };
        for (int a=0;a<81;a++) {
            if (owner(s.sq[a])!=us || !reaches(s,a,b)) continue;
            int t=kind(s.sq[a]);
            if (legalRank(t)) consider(a,b);
            if (t<=Rook && std::min(distance(a),distance(b))<3) consider(a,b,true);
        }
        if (!allowDrops || s.sq[b]) continue;
        bool pawn=false;
        for (int i=b%9;i<81;i+=9) pawn|=s.sq[i]==piece(us,Pawn);
        for (int t=Pawn;t<=Gold;t++)
            if (s.stock[us][t] && legalRank(t) && !(pawn && t==Pawn)) consider(80+t,b);
    }
    std::sort(result.begin(),result.end());
    return result;
}

void checkAllSquares() {
    // why: 利きの表の添字、端の折り返し、64ビット境界をまたぐ長い利きを照合する。
    std::mt19937 rng(7823);
    for (int sample=0;sample<6;sample++) {
        State s;
        Bits occupied=0;
        for (int i=0;i<81;i++) if (rng()%6<unsigned(sample)) {
            s.sq[i]=Pawn;
            occupied|=bit(i);
        }
        for (int side=0;side<2;side++) for (int t=Pawn;t<=Dragon;t++) for (int a=0;a<81;a++) {
            auto saved=s.sq[a];
            s.sq[a]=piece(side,t);
            Bits expected=0;
            for (int b=0;b<81;b++) if (reaches(s,a,b)) expected|=bit(b);
            REQUIRE(attacks(s.sq[a],a,occupied)==expected);
            s.sq[a]=saved;
        }
    }
}

void checkSequences() {
    // why: 両王手、片玉、ピンされた守備駒、持駒の多い局面から全生成モードの過不足と重複を検出する。
    std::mt19937 rng(27613);
    const std::string_view samples[]={
        Initial,
        "4k4/9/9/4s4/9/4S4/9/9/4K4 b RBGN2L8Prbgn2l8p 1",
        "R2skl3/9/4G4/9/9/9/9/9/9 b P 1",
        "3skl3/9/4G4/9/9/9/9/9/9 b P 1",
        "4k4/9/4R1B2/9/9/9/9/9/4K4 w gs 1",
        "4k4/9/9/9/9/9/9/9/4K4 w RBGSNLPrbgsnlp 1"
    };
    for (auto text:samples) {
        auto s=position(text);
        for (int ply=0;ply<128;ply++) {
            List actual;
            for (Gen mode:{Gen::Checks,Gen::Tactical,Gen::All}) {
                auto expected=enumerate(s,mode);
                legal(s,actual,mode);
                std::sort(actual.items,actual.items+actual.count);
                REQUIRE(std::equal(expected.begin(),expected.end(),actual.begin(),actual.end()));
            }
            if (!actual.count) break;
            apply(s,actual.items[rng()%actual.count]);
        }
    }
}

uint64_t perft(const State& s,int depth) {
    List moves;
    legal(s,moves);
    if (depth==1) return moves.count;
    uint64_t count=0;
    for (Move m:moves) {
        State next=s;
        apply(next,m);
        count+=perft(next,depth-1);
    }
    return count;
}

void checkPerft(bool deep) {
    // why: 平手からの既知の合法手列総数で、着手と次局面の生成をまとめて検査する。
    constexpr uint64_t totals[]={1,30,900,25470,719731,19861490,547581517};
    auto start=position(Initial);
    for (int depth=1;depth<=(deep ? 6 : 4);depth++) {
        auto count=perft(start,depth);
        std::cout<<"perft("<<depth<<") = "<<count<<'\n';
        REQUIRE(count==totals[depth]);
    }
}
}

int main(int argc,char**) {
    // why: 最適化ビルドでも検査を省略せず、失敗を終了コードに反映する。
    readBoard();
    rejectInvalid();
    checkMoveText();
    updatePosition();
    checkAttacks();
    checkPawnDrops();
    checkModes();
    checkDeclaration();
    checkAllSquares();
    checkSequences();
    checkPerft(argc>1);
}
