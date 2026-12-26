#include "mate.hpp"
#include "time_control.hpp"
#include <algorithm>
#include <charconv>
#include <iostream>
#include <mutex>
#include <sstream>
#include <thread>

namespace shogi {
namespace {
using namespace std::chrono;
using Words = std::vector<std::string>;

void send(const std::string& text) {
    static std::mutex output;
    std::lock_guard<std::mutex> lock(output);
    std::cout << text << std::endl;
}

void identify() {
    send("id name Kohaku 1.0\n"
         "id author Codex\n"
         "option name USI_Hash type spin default 64 min 1 max 512\n"
         "option name USI_Ponder type check default false\n"
         "option name UseBook type check default true\n"
         "option name MoveOverhead type spin default 80 min 0 max 5000\n"
         "usiok");
}

int number(const std::string& text,int limit=86400000) {
    unsigned long long value=0;
    auto end=text.data()+text.size();
    auto result=std::from_chars(text.data(),end,value);
    if (result.ec!=std::errc{} || result.ptr!=end) return 0;
    return value>static_cast<unsigned>(limit) ? limit : int(value);
}

Move lookup(const Moves& legal,const std::string& text) {
    for (Move m:legal) if (usi(m)==text) return m;
    return 0;
}

/// 局面と千日手判定に必要な実戦履歴。
struct Game {
    Position pos;
    std::vector<Record> history;
    int ply=0;
};

// 入力途中の失敗によって前の局面を壊さないよう、一時領域で全手順を再生する。
bool set_position(const Words& w,Game& game) {
    Game next;
    size_t i=2;
    if (w.size()>=2 && w[1]=="startpos") {
        if (!parse_sfen(START,next.pos)) return false;
    } else if (w.size()>=6 && w[1]=="sfen") {
        if (!parse_sfen(w[2]+" "+w[3]+" "+w[4]+" "+w[5],next.pos)) return false;
        next.ply=std::max(0,number(w[5],10000)-1);
        i=6;
    } else return false;
    next.history.push_back({next.pos.key,in_check(next.pos)});
    if (i<w.size() && w[i++]!="moves") return false;
    for (;i<w.size();++i) {
        Moves legal;
        generate(next.pos,legal);
        Move m=lookup(legal,w[i]);
        if (!m) return false;
        play(next.pos,m);
        ++next.ply;
        next.history.push_back({next.pos.key,in_check(next.pos)});
    }
    game=std::move(next);
    return true;
}

/// 探索を開始してから変更しないGUI設定。
struct Options {
    bool use_book=true, ponder=false;
    int overhead=80, hash=64;
};

/// goの指定。先読み時はponderhit後の時計も保持しておく。
struct Request {
    TimeControl clock;
    Limits limits;
    bool infinite=false, ponder=false, mate=false, restricted=false, depth_set=false;
    bool clock_set=false;
    int mate_ms=-1;
};

Request parse_go(const Words& w,const Position& p) {
    Request r;
    bool moves=false;
    Moves legal;
    for (size_t i=1;i<w.size();++i) {
        const std::string& key=w[i];
        if (key=="searchmoves") {
            moves=r.restricted=true;
            generate(p,legal);
            continue;
        }
        if (moves) {
            if (Move m=lookup(legal,key)) {
                r.limits.allowed.push_back(m);
                continue;
            }
        }
        if (key=="infinite") r.infinite=true;
        else if (key=="ponder") r.ponder=true;
        else if (key=="mate") {
            r.mate=true;
            if (i+1<w.size() && w[++i]!="infinite") r.mate_ms=number(w[i]);
        } else if (i+1<w.size()) {
            auto& val=w[i+1];
            if (key=="depth") {
                r.depth_set=true;
                r.limits.depth=std::max(1,number(val,100));
            } else if (key=="nodes") r.limits.nodes=std::max(1,number(val,2000000000));
            else {
                if (key=="btime" || key=="wtime") r.clock.remaining[key=="wtime"]=number(val);
                else if (key=="binc" || key=="winc") r.clock.increment[key=="winc"]=number(val);
                else if (key=="byoyomi") r.clock.byoyomi=number(val);
                else if (key=="movetime") r.clock.movetime=number(val);
                else continue;
                r.clock_set=true;
            }
            ++i;
        }
    }
    // 時計の指定があるのに自分の残り時間が省略された場合は0とみなす。
    if (!r.clock_set && !r.depth_set && !r.limits.nodes) {
        r.clock.movetime=1000;
        r.clock_set=true;
    }
    return r;
}

void report(const Result& r, Clock::time_point start) {
    auto ms=std::max<int64_t>(1,duration_cast<milliseconds>(Clock::now()-start).count());
    std::ostringstream out;
    out<<"info depth "<<r.depth<<" time "<<ms<<" nodes "<<r.nodes
       <<" nps "<<r.nodes*1000/ms<<" score ";
    if (std::abs(r.score)>=MATE-128)
        out<<"mate "<<(r.score>0 ? MATE-r.score : -MATE-r.score);
    else out<<"cp "<<r.score;
    if (!r.pv.empty()) {
        out<<" pv";
        for (Move m:r.pv) out<<' '<<usi(m);
    }
    send(out.str());
}

std::string think(const Game& game,Request req,Options opt,Clock::time_point start,
                  const std::atomic<bool>& stop) {
    const Position& p=game.pos;
    auto& limits=req.limits;
    if (req.mate) {
        auto deadline=Clock::time_point::max();
        if (req.mate_ms>=0) {
            int margin=std::min(req.mate_ms/5,opt.overhead);
            deadline=start+milliseconds(req.mate_ms-margin);
        }
        auto proof=solve_mate(p,31,deadline,stop);
        if (proof.status==Proof::Escape) return "checkmate nomate";
        if (proof.status==Proof::Unknown) return "checkmate timeout";
        std::string line="checkmate";
        for (Move m:proof.line) line+=" "+usi(m);
        return line;
    }
    if (req.restricted && limits.allowed.empty()) return "bestmove resign";
    if (!req.restricted && declare_win(p)) return "bestmove win";
    const auto& t=req.clock;
    bool timed=!req.ponder && !req.infinite && req.clock_set;
    if (timed) {
        auto b=budget(t,p.side,game.ply,opt.overhead);
        limits.soft=start+milliseconds(b.soft);
        limits.hard=start+milliseconds(b.hard);
    }
    // 定跡は対局時にのみ利用し、解析時の深さや候補手の指定を優先する。
    if (timed && opt.use_book && !req.restricted && !req.depth_set && !limits.nodes) {
        if (Move m=book(p)) {
            Moves legal;
            generate(p,legal);
            if (std::find(legal.begin(),legal.end(),m)!=legal.end()) {
                send("info string book "+usi(m));
                return "bestmove "+usi(m);
            }
        }
    }

    Result result;
    if (!req.restricted && !limits.nodes && !req.depth_set && !stop) {
        // 短い詰みを優先するが、通常探索の時間を残す。時間切れは必ず通常探索に渡す。
        auto slice=timed ? std::min(milliseconds(60),
            duration_cast<milliseconds>((limits.soft-start)/20)) : milliseconds(60);
        if (slice.count()>0) {
            auto proof=solve_mate(p,7,start+slice,stop,game.history);
            if (proof.status==Proof::Mate) {
                int plies=int(proof.line.size());
                result={proof.line.front(),MATE-plies,plies,proof.nodes,proof.line};
                report(result,start);
            }
        }
    }
    if (!result.best) {
        result=search(p,game.history,limits,stop,[&](const Result& r){ report(r,start); });
    }
    if (!result.best) return "bestmove resign";
    std::string reply="bestmove "+usi(result.best);
    if (opt.ponder && result.pv.size()>=2) reply+=" ponder "+usi(result.pv[1]);
    return reply;
}

/// 入力待ちと探索を分離し、探索を終了してから局面や置換表を変更する。
class Session {
    Game game;
    Options options;
    std::atomic<bool> stop{false};
    std::thread worker;
    Request current;
    std::string deferred;
    int hash_mb=0;

    void finish(bool emit) {
        if (!worker.joinable()) return;
        stop=true;
        worker.join();
        if (emit && !deferred.empty()) send(deferred);
        deferred.clear();
    }

    void begin(Clock::time_point start) {
        stop=false;
        worker=std::thread([this,start]() {
            auto reply=think(game,current,options,start,stop);
            if (current.infinite || current.ponder) deferred=std::move(reply);
            else send(reply);
        });
    }

    void option(const Words& w) {
        if (w.size()!=5 || w[1]!="name" || w[3]!="value") return;
        if (w[2]=="USI_Hash") options.hash=std::max(1,number(w[4],512));
        if (w[2]=="USI_Ponder") options.ponder=w[4]=="true";
        if (w[2]=="UseBook") options.use_book=w[4]=="true";
        if (w[2]=="MoveOverhead") options.overhead=number(w[4],5000);
    }

public:
    /// USIの一行を処理する。終了要求では探索を回収してから戻る。
    void run() {
        set_position({"position","startpos"},game);
        std::string line;
        while (std::getline(std::cin,line)) {
            auto start=Clock::now();
            std::istringstream input(line);
            Words w;
            for (std::string s;input>>s;) w.push_back(s);
            if (w.empty()) continue;
            auto& cmd=w[0];
            if (cmd=="quit") break;
            if (cmd=="usi") identify();
            else if (cmd=="isready") {
                if (!worker.joinable() && hash_mb!=options.hash) {
                    resize_hash(options.hash);
                    hash_mb=options.hash;
                    book(game.pos);
                }
                send("readyok");
            } else if (cmd=="stop") finish(true);
            else if (cmd=="ponderhit" && worker.joinable() && current.ponder) {
                // 先読み中の置換表を引き継ぎ、着手確定の時点から時計を進める。
                finish(false);
                current.ponder=false;
                begin(start);
            } else if (cmd=="go") {
                finish(false);
                current=parse_go(w,game.pos);
                begin(start);
            } else if (cmd=="position") {
                finish(false);
                if (!set_position(w,game)) send("info string invalid position");
            } else if (cmd=="setoption") {
                finish(false);
                option(w);
            } else if (cmd=="usinewgame" || cmd=="gameover") {
                finish(false);
                if (cmd=="usinewgame") {
                    clear_hash();
                    set_position({"position","startpos"},game);
                }
            }
        }
        finish(false);
    }
};
}
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    shogi::Session session;
    session.run();
}
