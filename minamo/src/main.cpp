#include "control.h"
#include "mate.h"
#include <algorithm>
#include <charconv>
#include <iostream>
#include <mutex>
#include <sstream>
#include <thread>

namespace minamo {
namespace {
using namespace std::chrono;
constexpr int DefaultOverhead=60;

void writeLine(const std::string& line) {
    static std::mutex console;
    std::lock_guard lock(console);
    std::cout<<line<<'\n'<<std::flush;
}

int bounded(std::string_view text,int lower,int upper,int fallback) {
    int n;
    auto end=text.data()+text.size();
    auto read=std::from_chars(text.data(),end,n);
    if (read.ec!=std::errc{} || read.ptr!=end) return fallback;
    return std::clamp(n,lower,upper);
}

void introduce() {
    writeLine("id name Minamo 1.0\n"
              "id author Codex\n"
              "option name USI_Hash type spin default 64 min 1 max 512\n"
              "option name USI_Ponder type check default false\n"
              "option name UseBook type check default true\n"
              "option name MoveOverhead type spin default "+std::to_string(DefaultOverhead)+
              " min 1 max 5000\n"
              "usiok");
}

/// 現在の手番と、千日手判定に必要な局面の列。
struct Game {
    State state;
    int ply=0;
    std::vector<Visit> past;
};

Move resolve(const List& moves,const std::string& word) {
    for (Move m:moves)
        if (notation(m)==word) return m;
    return 0;
}

// 全手順を再生し終えるまで対局中の局面と履歴は置き換えない。
bool receivePosition(std::istream& input,Game& live) {
    Game game;
    std::string token;
    input>>token;
    if (token=="sfen") {
        std::string board,player,stock,number;
        if (!(input>>board>>player>>stock>>number)) return false;
        if (!load(board+" "+player+" "+stock+" "+number,game.state)) return false;
        game.ply=bounded(number,1,1000000,1)-1;
    } else if (token!="startpos" || !load(Initial,game.state)) return false;
    auto record=[&]{ game.past.push_back({game.state.key,checked(game.state)}); };
    record();
    if ((input>>token) && token!="moves") return false;
    while (input>>token) {
        List moves;
        legal(game.state,moves);
        Move m=resolve(moves,token);
        if (!m) return false;
        apply(game.state,m);
        ++game.ply;
        record();
    }
    live=std::move(game);
    return true;
}

void show(const Analysis& result,Clock::time_point start) {
    int64_t ms=std::max<int64_t>(1,duration_cast<milliseconds>(Clock::now()-start).count());
    std::ostringstream line;
    line<<"info depth "<<result.depth<<" nodes "<<result.nodes<<" time "<<ms
        <<" nps "<<result.nodes*1000/ms<<" score ";
    if (result.score>=MateBound) line<<"mate "<<Mate-result.score;
    else if (result.score<=-MateBound) line<<"mate "<<-Mate-result.score;
    else line<<"cp "<<result.score;
    if (!result.pv.empty()) {
        line<<" pv";
        for (Move m:result.pv) line<<' '<<notation(m);
    }
    writeLine(line.str());
}

/// 読み取りは入力スレッド、探索はワーカーで実行する。局面と設定の変更前に必ず合流する。
class Engine {
    Game game;
    int memory=64, allocated=0, overhead=DefaultOverhead;
    bool suggest=false, useBook=true;
    Request order;
    std::thread worker;
    std::atomic<bool> cancel{false};
    std::string held;

    void resetPosition() {
        std::istringstream input("startpos");
        receivePosition(input,game);
    }

    void settings(std::istream& in) {
        std::string name,value,key,setting;
        if (!(in>>name>>key>>value>>setting) || name!="name" || value!="value") return;
        if (key=="USI_Hash") memory=bounded(setting,1,512,memory);
        if (key=="MoveOverhead") overhead=bounded(setting,1,5000,overhead);
        if (key=="USI_Ponder") suggest=setting=="true";
        if (key=="UseBook") useBook=setting=="true";
    }

    std::string choose(Clock::time_point start) {
        const auto& pos=game.state;
        Limits limits;
        limits.depth=order.depth;
        limits.nodes=order.nodes;
        if (order.timed && !order.ponder && !order.infinite) {
            auto [target,maximum]=allocate(order,pos.turn,game.ply,overhead);
            limits.soft=start+milliseconds(target);
            limits.hard=start+milliseconds(maximum);
        }
        if (order.mate) {
            auto result=prove(pos,game.past,limits.hard,cancel);
            if (result.verdict==Verdict::Pending) return "checkmate timeout";
            if (result.verdict==Verdict::Escaped) return "checkmate nomate";
            std::string reply="checkmate";
            for (Move m:result.pv) reply+=" "+notation(m);
            return reply;
        }
        if (order.restricted) {
            List valid;
            legal(pos,valid);
            for (auto& word:order.choices)
                if (Move m=resolve(valid,word)) limits.allowed.push_back(m);
            if (limits.allowed.empty()) return "bestmove resign";
        } else if (canDeclare(pos)) return "bestmove win";

        // 実戦では通常探索の予算を確保する。手数・ノード・候補指定のある解析は除く。
        if (!order.restricted && !order.nodes && order.depth==96 && limits.soft!=Clock::time_point::max()) {
            List moves;
            legal(pos,moves);
            if (!moves.count) return "bestmove resign";
            if (moves.count==1) return "bestmove "+notation(moves.items[0]);
            if (useBook && game.ply<48) {
                if (Move m=opening(pos)) {
                    writeLine("info string book "+notation(m));
                    return "bestmove "+notation(m);
                }
            }
            auto slice=std::min(milliseconds(80),duration_cast<milliseconds>((limits.soft-start)/20));
            if (slice.count()>0) {
                auto result=prove(pos,game.past,start+slice,cancel,31);
                if (result.verdict==Verdict::Won) {
                    int n=int(result.pv.size());
                    show({result.pv.front(),Mate-n,n,result.nodes,result.pv},start);
                    std::string reply="bestmove "+notation(result.pv.front());
                    if (suggest && n>1) reply+=" ponder "+notation(result.pv[1]);
                    return reply;
                }
            }
        }
        Analysis answer=search(pos,game.past,limits,cancel,[&](const Analysis& a){show(a,start);});
        if (!answer.best) return "bestmove resign";
        std::string reply="bestmove "+notation(answer.best);
        if (suggest && answer.pv.size()>1) reply+=" ponder "+notation(answer.pv[1]);
        return reply;
    }

    void start(Clock::time_point at) {
        cancel=false;
        worker=std::thread([this,at]{
            std::string result=choose(at);
            if (!order.mate && (order.ponder || order.infinite)) held=std::move(result);
            else writeLine(result);
        });
    }

    void settle(bool send=false) {
        if (!worker.joinable()) return;
        cancel=true;
        worker.join();
        if (send && !held.empty()) writeLine(held);
        held.clear();
    }

public:
    /// 一つのUSI接続を処理する。先読み確定時は蓄積した置換表を保持する。
    void run() {
        resetPosition();
        std::string text;
        while (std::getline(std::cin,text)) {
            auto now=Clock::now();
            std::istringstream input(text);
            std::string command;
            if (!(input>>command)) continue;
            if (command=="quit") break;
            if (command=="usi") introduce();
            if (command=="isready") {
                if (useBook && !worker.joinable()) opening(game.state);
                if (!worker.joinable() && memory!=allocated) {
                    hashSize(memory);
                    allocated=memory;
                }
                writeLine("readyok");
            }
            if (command=="stop") settle(true);
            if (command=="ponderhit" && worker.joinable() && order.ponder) {
                settle();
                order.ponder=false;
                start(now);
            }
            if (command=="go") {
                settle();
                order=parseGo(text);
                start(now);
            }
            if (command=="position") {
                settle();
                if (!receivePosition(input,game)) writeLine("info string invalid position");
            }
            if (command=="setoption") {
                settle();
                settings(input);
            }
            if (command=="gameover") settle();
            if (command=="usinewgame") {
                settle();
                newGame();
                resetPosition();
            }
        }
        settle();
    }
};
}
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    minamo::Engine engine;
    engine.run();
}
