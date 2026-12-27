#include "mate.hpp"
#include "opening.hpp"
#include "time.hpp"
#include <algorithm>
#include <atomic>
#include <charconv>
#include <chrono>
#include <iostream>
#include <mutex>
#include <sstream>
#include <thread>

namespace {
using namespace dawn;
using Words=std::vector<std::string>;
using Millis=long long;

Millis now() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}
void say(const std::string &message) {
    static std::mutex lock;
    std::lock_guard<std::mutex> guard(lock);
    std::cout<<message<<std::endl;
}
std::string sequence(const std::vector<Move> &pv) {
    std::string text;
    for (auto m:pv) {text+=' '; text+=notation(m);}
    return text;
}
Millis number(const std::string &word,Millis max=1000000000) {
    Millis n=0;
    const char *end=word.data()+word.size();
    auto r=std::from_chars(word.data(),end,n);
    if (r.ec!=std::errc{}||r.ptr!=end||n<0) throw std::invalid_argument("数値");
    return std::min(max,n);
}

/// positionコマンドの全体を検証してから対局を置き換える。
struct Game {
    Board b=read(Start);
    Path path={{b.key,false}};

    /// SFENまたは平手の開始位置と合法な棋譜を読み込む。
    void load(const Words &w) {
        size_t i=2;
        if (w.at(1)=="sfen") {
            b=read(w.at(2)+" "+w.at(3)+" "+w.at(4)+" "+w.at(5));
            path={{b.key,bool(b.check)}};
            i=6;
        } else if (w[1]!="startpos") throw std::invalid_argument("開始局面");
        if (i<w.size()&&w[i++]!="moves") throw std::invalid_argument("手順");
        for (;i<w.size();++i) {
            Move m=findMove(b,w[i]);
            if (!m) throw std::invalid_argument("非合法手");
            b=play(b,m);
            path.push_back({b.key,bool(b.check)});
        }
    }
};

/// 1回の思考に固有の制限とモード。
struct Request {
    bool infinite=false,ponder=false,mate=false,timed=false,analysis=false;
    Millis mateTime=-1;
    Clock clock;
    Limits limits;

    /// 未指定の相手側の時計や次回加算を現在の支出額に入れない。
    Request(const Words &w,const Board &b) {
        bool list=false;
        for (size_t i=1;i<w.size();++i) {
            auto &k=w[i];
            if (k=="ponder") ponder=true;
            else if (k=="infinite") infinite=true;
            else if (k=="mate") {
                mate=true;
                if (w.at(++i)!="infinite") mateTime=number(w[i]);
            } else if (k=="searchmoves") list=limits.restricted=true;
            else if (k=="depth") {analysis=true; limits.depth=number(w.at(++i),MaxPly-2);}
            else if (k=="nodes") {analysis=true; limits.nodes=number(w.at(++i),INT64_MAX);}
            else if (k=="byoyomi"||k=="movetime"||k=="btime"||k=="wtime"||k=="binc"||k=="winc") {
                timed=true;
                auto n=number(w.at(++i));
                if (k=="byoyomi") clock.byoyomi=n;
                else if (k=="movetime") clock.fixed=n;
                else if (k.front()==(b.turn?'w':'b')) {
                    if (k.size()==5) clock.remain=n;
                    else clock.increment=n;
                }
            } else if (list) {
                Move m=findMove(b,k);
                if (m) limits.candidates.push_back(m);
            }
        }
        if (!timed&&!analysis&&!infinite&&!mate) {timed=true; clock.fixed=1000;}
    }
};

/// 入力処理と1本の探索スレッドを同期する。局面の変更は探索終了後に限る。
class Engine {
    Game game;
    std::unique_ptr<Search> search;
    int hash=64,overhead=100;
    bool ponderOutput=false,useBook=true;
    std::thread worker;
    std::atomic<bool> stopped{false};
    std::atomic<Millis> start{0};

    void halt() {
        stopped=true;
        if (worker.joinable()) worker.join();
    }
    void prepare() {
        if (!search) search=std::make_unique<Search>(hash);
    }
    void report(const Result &r,Millis elapsed) {
        std::ostringstream out;
        out<<"info depth "<<r.depth<<" time "<<elapsed<<" nodes "<<r.nodes
           <<" nps "<<1000*r.nodes/std::max<Millis>(1,elapsed)<<" score ";
        if (std::abs(r.score)>=Mate-MaxPly)
            out<<"mate "<<(r.score<0?-1:1)*(Mate-std::abs(r.score));
        else out<<"cp "<<r.score;
        out<<" pv"<<sequence(r.pv);
        say(out.str());
    }
    void think(Request req,Millis began) {
        auto &b=game.b;
        auto &l=req.limits;
        Budget times=budget(req.clock,overhead,b.ply);
        auto expired=[&](Millis ms) {
            auto clock=start.load();
            return stopped||(clock>=0&&now()-clock>=ms);
        };
        if (req.mate) {
            auto p=solve(b,game.path,[&]{
                return stopped||(req.mateTime>=0&&expired(std::max<Millis>(0,req.mateTime-3)));
            });
            say("checkmate"+(p.verdict==Verdict::Mate?sequence(p.line):
                              p.verdict==Verdict::Escape?" nomate":" timeout"));
            return;
        }
        auto wait=[&] {
            while (!stopped&&(req.infinite||start<0))
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
        };
        if (!l.restricted&&declaration(b)) {wait(); say("bestmove win"); return;}
        bool normal=req.timed&&!req.analysis&&!req.infinite&&!req.ponder&&!l.restricted;
        if (normal) {
            List all;
            generate(b,all);
            if (all.size<=1) {
                say("bestmove "+notation(all.size?all.moves[0]:0));
                return;
            }
            if (useBook&&game.path.size()<41) {
                if (Move m=book(b)) {say("bestmove "+notation(m)); return;}
            }
            if (times.soft>=15&&(b.ply>12||game.path.size()==1))
                if (tryMate(std::min<Millis>(90,times.soft/15),began)) return;
        }
        l.abort=[&]{return stopped||(req.timed&&!req.infinite&&expired(times.hard));};
        l.finish=[&]{return req.timed&&!req.infinite&&expired(times.soft);};
        auto r=search->run(b,game.path,l,[&](const Result &x){report(x,now()-began);});
        wait();
        std::string text=r.pv.empty()?"resign":notation(r.pv[0]);
        if (ponderOutput&&r.pv.size()>1) text+=" ponder "+notation(r.pv[1]);
        say("bestmove "+text);
    }
    bool tryMate(Millis ms,Millis began) {
        auto p=solve(game.b,game.path,[&]{return stopped||now()-began>=ms;},120000);
        if (p.verdict!=Verdict::Mate) return false;
        int n=int(p.line.size());
        report({p.line,uint64_t(p.nodes),Mate-n,n},now()-began);
        std::string text=notation(p.line[0]);
        if (ponderOutput&&n>1) text+=" ponder "+notation(p.line[1]);
        say("bestmove "+text);
        return true;
    }
    void option(const Words &w) {
        if (w.size()!=5||w[1]!="name"||w[3]!="value") return;
        if (w[2]=="USI_Hash") {
            int mb=std::max<Millis>(1,number(w[4],1024));
            if (mb!=hash) {hash=mb; search.reset();}
        } else if (w[2]=="MoveOverhead") overhead=number(w[4],5000);
        else if (w[2]=="UseBook") useBook=w[4]=="true";
        else if (w[2]=="USI_Ponder") ponderOutput=w[4]=="true";
    }

public:
    /// 入力の終端でも探索スレッドが局面を参照し終えるのを待つ。
    ~Engine() {halt();}

    /// 1行を処理する。quitでのみ読み取り終了を要求する。
    bool accept(const Words &w) {
        if (w.empty()) return true;
        auto &cmd=w[0];
        if (cmd=="quit") return false;
        if (cmd=="usi") {
            say("id name Akatsuki 1.0\nid author Akatsuki Project\n"
                "option name USI_Hash type spin default 64 min 1 max 1024\n"
                "option name USI_Ponder type check default false\n"
                "option name UseBook type check default true\n"
                "option name MoveOverhead type spin default 100 min 0 max 5000\nusiok");
        } else if (cmd=="isready") {prepare(); say("readyok");}
        else if (cmd=="ponderhit") {
            Millis waiting=-1;
            start.compare_exchange_strong(waiting,now());
        } else if (cmd=="stop"||cmd=="gameover") halt();
        else if (cmd=="setoption") {halt(); option(w);}
        else if (cmd=="usinewgame") {halt(); prepare(); search->reset();}
        else if (cmd=="position") {
            halt();
            Game pending;
            pending.load(w);
            game=std::move(pending);
        } else if (cmd=="go") {
            auto began=now();
            halt(); prepare();
            Request request(w,game.b);
            stopped=false;
            start=request.ponder?-1:began;
            worker=std::thread(&Engine::think,this,std::move(request),began);
        }
        return true;
    }
};
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    Engine engine;
    std::string line;
    while (std::getline(std::cin,line)) {
        if (line.size()>65536) {say("info string invalid length"); continue;}
        std::istringstream input(line);
        Words tokens;
        for (std::string word; input>>word;) tokens.push_back(word);
        try {
            if (!engine.accept(tokens)) break;
        } catch (const std::exception &) {
            say("info string invalid "+tokens.front());
            if (tokens.front()=="go") say("bestmove resign");
        }
    }
}
