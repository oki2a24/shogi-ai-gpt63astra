#include "shogi.hpp"
#include <cassert>
#include <iostream>
#include <set>
#include <random>
#include <cstdlib>
#include <map>
#include <algorithm>

using namespace shogi;

static Position parse(const std::string& s) {
    Position p;
    if (!parse_sfen(s,p)) {
        std::cerr << "SFEN受理失敗 " << s << '\n';
        std::abort();
    }
    return p;
}

static std::set<std::string> legal(const Position& p, bool tactical=false) {
    Moves list;
    generate(p,list,tactical);
    std::set<std::string> result;
    for (Move m : list) {
        Position q=p;
        play(q,m);
        assert(!attacked(q,q.king[p.side],q.side));
        assert(result.insert(usi(m)).second);
    }
    return result;
}

static uint64_t perft(const Position& p, int depth) {
    Moves list;
    generate(p,list);
    if (depth==1) return list.size;
    uint64_t n=0;
    for (Move m:list) {
        Position q=p;
        play(q,m);
        n+=perft(q,depth-1);
    }
    return n;
}

static void test_start() {
    // why: 駒の動きと成り・取り・駒打ちを含む全分岐を既知の平手局面数と照合する。
    Position p=parse(START);
    assert(legal(p).size()==30);
    assert(legal(p,true).empty());
    assert(perft(p,2)==900);
    assert(perft(p,3)==25470);
    assert(perft(p,4)==719731);
    assert(perft(p,5)==19861490);
}

static void test_drop() {
    // why: 二歩、成駒と生駒の混同、および後手の行き所のない駒打ちを検出する。
    auto m=legal(parse("4k4/9/9/9/3p+p4/9/9/9/4K4 w pln 1"));
    assert(!m.count("P*6d") && m.count("P*5d"));
    assert(!m.count("P*4i") && !m.count("L*4i") && !m.count("N*4h"));
    assert(m.count("P*4h") && m.count("L*4h") && m.count("N*4g"));
}

static void test_pawn_mate() {
    // why: 打ち歩詰めだけを除外し、突き歩詰めや別の駒で取れる歩打ちは許す。
    assert(!legal(parse("3lkl3/3p1p3/4G4/9/9/9/9/9/K8 b P 1")).count("P*5b"));
    assert(legal(parse("3skl3/3p1p3/4G4/9/9/9/9/9/K8 b P 1")).count("P*5b"));
    assert(legal(parse("3lkl3/3p1p3/9/9/9/9/9/9/K8 b P 1")).count("P*5b"));
    assert(legal(parse("3lkl3/3p1p3/3GP4/9/9/9/9/9/K8 b - 1")).count("5c5b"));
}

static void test_promote() {
    // why: 強制成りと任意成りの境目で不成の有無を間違えない。
    Position p=parse("8k/4P4/2N6/6S2/9/9/9/9/K8 b - 1");
    auto m=legal(p);
    assert(m.count("5b5a+") && !m.count("5b5a"));
    assert(m.count("7c8a+") && !m.count("7c8a"));
    assert(m.count("3d4c+") && m.count("3d4c"));
    auto forcing=legal(p,true);
    assert(forcing.count("3d4c+") && !forcing.count("3d4c"));
}

static void test_checks() {
    // why: ピン、両王手、玉を通り抜ける利き、静止探索での合駒の欠落を検出する。
    auto pin=legal(parse("k3r4/9/9/9/9/9/9/4S4/4K4 b - 1"));
    assert(!pin.count("5h4g") && pin.count("5h5g"));
    Position p=parse("k3r4/9/9/9/9/9/9/4K4/9 b S 1");
    assert(in_check(p) && legal(p,true)==legal(p));
    assert(!legal(p).count("5h5i") && legal(p).count("S*5g"));
    auto dbl=legal(parse("k3r4/9/9/9/9/9/2b6/9/4K4 b S 1"));
    assert(!dbl.empty());
    for (auto& s:dbl) assert(s.substr(0,2)=="5i");
    assert(in_check(parse("4k4/9/3N5/9/9/9/9/9/K8 w - 1")));
    assert(legal(parse("3lkl3/3pGp3/4G4/9/9/9/9/9/9 w - 1")).empty());
}

static void test_update() {
    // why: 成駒を取った後、手駒を打った後も局面キーがSFEN再構成と一致する必要がある。
    Position p=parse("k8/9/4+b4/4R4/9/9/9/9/K8 b - 1");
    play(p,move(31,22,true));
    assert(p.key==parse("k8/9/4+R4/9/9/9/9/9/K8 w B 2").key);
    assert(p.hand[BLACK][B]==1 && p.board[22]==D && p.board[31]==0);
    play(p,move(0,9));
    assert(p.king[WHITE]==9);
    play(p,move(81+B,40));
    assert(p.key==parse("9/k8/4+R4/9/4B4/9/9/9/K8 w - 4").key);
    assert(p.hand[BLACK][B]==0);
}

static void test_sfen() {
    // why: 壊れた盤面や過大な手駒で局面を更新させない。
    Position p=parse(START);
    for (auto bad:{"","4k4/9/9/9/9/9/9/9/4K4 x - 1","4k4/9/9/9/9/9/9/9/4K4 b 19P 1",
                   "4k4/9/9/9/9/9/9/9/4K5 b - 1","4k4/9/9/9/9/9/9/9/4+K4 b - 1",
                   "4k4/9/9/9/9/9/9/9/4K4 b - 1x","4k4/9/9/9/9/9/9/9/4K4 b 99999999999P 1"})
        assert(!parse_sfen(bad,p));
    assert(p.key==parse(START).key);
}

static void test_declaration() {
    // why: 宣言勝ちの先手28点・後手27点と敵陣内10枚の境界を区別する。
    assert(declare_win(parse("4K4/PPPPPPPPP/4L4/9/9/9/9/9/k8 b 2RB3G 1")));
    assert(!declare_win(parse("4K4/PPPPPPPPP/4L4/9/9/9/9/9/k8 b 2RB2G 1")));
    assert(declare_win(parse("8K/9/9/9/9/9/4l4/ppppppppp/4k4 w 2rb2g 1")));
    assert(!declare_win(parse("4K4/PPPPPPPPP/9/4L4/9/9/9/9/k8 b 2R2B 1")));
}

// テスト専用の総当たり判定。利き表を使わず、各マス間の変位を調べる。
static bool reaches(const Position& p,int a,int b) {
    if (a==b) return false;
    int dx=b%9-a%9, dy=b/9-a/9;
    int x=std::abs(dx), y=std::abs(dy);
    int forward=p.board[a]>0 ? -dy : dy;
    bool near=x<=1 && y<=1;
    switch (std::abs(p.board[a])) {
    case P: return forward==1 && x==0;
    case N: return forward==2 && x==1;
    case S: return near && (forward==1 || (forward==-1 && x==1));
    case G: case PP: case PL: case PN: case PS:
        return near && !(forward==-1 && x==1);
    case K: return near;
    case L: if (x || forward<=0) return false; break;
    case H: if (near) return true; [[fallthrough]];
    case B: if (x!=y) return false; break;
    case D: if (near) return true; [[fallthrough]];
    case R: if (x && y) return false; break;
    default: return false;
    }
    int step=(dx>0)-(dx<0)+9*((dy>0)-(dy<0));
    for (int sq=a+step;sq!=b;sq+=step) if (p.board[sq]) return false;
    return true;
}

static bool threatened(const Position& p,int side) {
    for (int a=0;a<81;++a)
        if (p.board[a]*sign(side)<0 && reaches(p,a,p.king[side])) return true;
    return false;
}

static std::set<Move> brute_force(const Position& p) {
    std::set<Move> result;
    int s=p.side;
    auto test=[&](Move m) {
        Position q=p;
        play(q,m);
        if (threatened(q,s)) return;
        if (from(m)==81+P && reaches(q,to(m),p.king[s^1]) && brute_force(q).empty()) return;
        result.insert(m);
    };
    for (int b=0;b<81;++b) {
        if (p.board[b]*sign(s)>0 || std::abs(p.board[b])==K) continue;
        int rank=s ? 8-b/9 : b/9;
        auto mobile=[rank](int t) {
            return t==N ? rank>=2 : rank>=1 || (t!=L && t!=P);
        };
        for (int a=0;a<81;++a) {
            int t=p.board[a]*sign(s);
            if (t<=0 || !reaches(p,a,b)) continue;
            if (mobile(t)) test(move(a,b));
            if ((t<=S || t==B || t==R) && (rank<3 || (s ? a/9>=6 : a/9<3)))
                test(move(a,b,true));
        }
        if (p.board[b]) continue;
        bool pawn=false;
        for (int a=b%9;a<81;a+=9) if (p.board[a]==P*sign(s)) pawn=true;
        for (int t=P;t<=R;++t) {
            if (p.hand[s][t] && mobile(t) && !(t==P && pawn)) test(move(81+t,b));
        }
    }
    return result;
}

static void filter_checks(const Position& p,Moves& all) {
    generate(p,all);
    int n=0;
    for (Move m:all) {
        auto q=p;
        play(q,m);
        if (in_check(q)) all.data[n++]=m;
    }
    all.size=n;
}

static void test_check_moves(const Position& p) {
    // why: 開き王手・成りで変化する利き・自玉への王手を解く逆王手を落とさない。
    Moves expected, checks;
    filter_checks(p,expected);
    generate_checks(p,checks);
    assert(std::is_permutation(expected.begin(),expected.end(),checks.begin(),checks.end()));
}

static void bench_checks() {
    // why: 同一の局面群で両方式を照合してから、局面の準備と照合を除いた生成時間を測る。
    std::mt19937 random(3413);
    std::vector<Position> positions;
    for (int game=0;game<300;++game) {
        Position p=parse(START);
        for (int ply=0;ply<300;++ply) {
            Moves list;
            generate(p,list);
            if (!list.size) break;
            test_check_moves(p);
            positions.push_back(p);
            play(p,list.data[random()%list.size]);
        }
    }
    std::cout << "乱数棋譜 " << positions.size() << "局面を各3巡\n";
    for (auto generator:{filter_checks,generate_checks}) {
        int64_t total=0;
        auto start=Clock::now();
        for (int pass=0;pass<3;++pass) {
            for (auto& p:positions) {
                Moves list;
                generator(p,list);
                total+=list.size;
            }
        }
        auto ns=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start);
        std::cout << (generator==filter_checks ? "全合法手から抽出 " : "王手専用 ")
                  << ns.count()/(3.0*positions.size()) << " ns/局面、王手 " << total << "手\n";
    }
}

static void test_differential() {
    // why: 長距離のピンや合駒など平手の浅い探索で出ない条件を、全マス総当たりと照合する。
    for (auto s:{"4k4/9/9/4G4/4R4/9/9/9/K8 b PLNSGBR 1",
                 "4k4/9/9/4K4/4L4/9/9/9/9 b P 1",
                 "4k4/9/9/3+R5/9/9/9/9/9 b RBG 1",
                 "9/9/9/3+R5/9/9/9/9/K8 b RBG 1",
                 "3lkl3/3p1p3/4G4/9/9/9/9/9/K8 b P 1",
                 "4k4/9/4R4/9/9/9/9/9/K8 b PLNS 1"})
        test_check_moves(parse(s));
    std::mt19937 random(271828);
    for (int game=0;game<8;++game) {
        auto p=parse(START);
        for (int ply=0;ply<180;++ply) {
            auto expected=brute_force(p);
            Moves list;
            generate(p,list);
            assert(list.size==int(expected.size()));
            assert((std::set<Move>(list.begin(),list.end())==expected));
            test_check_moves(p);
            bool check=threatened(p,p.side);
            assert(in_check(p)==check);
            Moves captures;
            generate(p,captures,true);
            for (Move m:list)
                if (!check && !p.board[to(m)] && !promotion(m)) expected.erase(m);
            assert((std::set<Move>(captures.begin(),captures.end())==expected));
            if (!list.size) break;
            play(p,list.data[random()%list.size]);
        }
    }
}

/// 平手からの対局を1手ずつ総当たり法で確認し、検証結果を即座に返す。
static int replay() {
    Position p=parse(START);
    std::map<uint64_t,int> visits{{p.key,1}};
    std::string text;
    for (int ply=1;std::cin>>text;++ply) {
        auto legal=brute_force(p);
        if (text=="resign" && legal.empty()) {
            std::cout << "resign" << std::endl;
            return 0;
        }
        if (text=="win" && declare_win(p)) {
            std::cout << "win" << std::endl;
            return 0;
        }
        Move found=0;
        for (Move m:legal)
            if (usi(m)==text) found=m;
        if (!found) {
            std::cerr << ply << "手目を受理できません " << text << '\n';
            return 1;
        }
        play(p,found);
        if (++visits[p.key]==4) {
            std::cout << "repetition" << std::endl;
            return 0;
        }
        std::cout << "ok" << std::endl;
    }
    return 0;
}

int main(int argc,char** argv) {
    // why: 個別の反則と多数の局面での網羅性を両方検証する。
    if (argc==2 && std::string(argv[1])=="--replay") return replay();
    if (argc==2 && std::string(argv[1])=="--bench-checks") {
        bench_checks();
        return 0;
    }
    test_differential();
    test_start();
    test_drop();
    test_pawn_mate();
    test_promote();
    test_checks();
    test_update();
    test_sfen();
    test_declaration();
    std::cout << "将棋ルール検証成功 (平手5手 19861490局面)\n";
}
