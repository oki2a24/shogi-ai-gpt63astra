#include "search.h"
#include "mate.h"
#include "book.h"
#include <algorithm>
#include <charconv>
#include <iostream>
#include <mutex>
#include <sstream>
#include <thread>
#include <condition_variable>

namespace hayate {
namespace {
using namespace std::chrono;
using Lines=std::vector<std::string>;
std::mutex output;
void send(std::string_view line){
    std::lock_guard lock(output);
    std::cout<<line<<'\n'<<std::flush;
}

int number(const std::string& text,int fallback){
    int x;
    auto end=text.data()+text.size();
    auto r=std::from_chars(text.data(),end,x);
    return r.ec==std::errc()&&r.ptr==end?std::clamp(x,0,1000000000):fallback;
}

/// 局面と棋譜を同時に確定し、不正な入力では直前の局面を保つ。
struct Game {
    Position p;
    std::vector<Event> past;
    /// 初期局面から開始する。
    Game(){parse(p,Start);past.push_back({p.id,false});}
    /// 全着手を合法手と照合する。
    bool load(const Lines& w){
        if(w.size()<2)return false;
        Game tmp;
        size_t i=2;
        if(w[1]=="sfen"){
            if(w.size()<6||!parse(tmp.p,w[2]+" "+w[3]+" "+w[4]+" "+w[5]))return false;
            i=6;
            tmp.past={{tmp.p.id,inCheck(tmp.p)}};
        }else if(w[1]!="startpos")return false;
        if(i<w.size()&&w[i++]!="moves")return false;
        for(;i<w.size();i++){
            Move m=findMove(tmp.p,w[i]);
            if(!m)return false;
            play(tmp.p,m);
            tmp.past.push_back({tmp.p.id,inCheck(tmp.p)});
        }
        *this=std::move(tmp);
        return true;
    }
};

/// 思考が完了しても、無限解析と予測読みは許可が出るまで出力を保留する。
struct Request {
    Budget budget;
    bool ponder=false,infinite=false,limited=false;
    int fixed=-1,remain=-1,byo=0,inc=0;
    /// 時間以外の制約も読み、候補は現局面の合法手だけを受け付ける。
    bool read(const Lines& w,const Position& p){
        for(size_t i=1;i<w.size();i++){
            auto& k=w[i];
            if(k=="infinite"){infinite=true;continue;}
            if(k=="ponder"){ponder=true;continue;}
            if(k=="searchmoves"){
                while(i+1<w.size()){
                    auto m=findMove(p,w[i+1]);
                    if(!m)break;
                    budget.choices.push_back(m);
                    i++;
                }
                if(budget.choices.empty())return false;
                continue;
            }
            if(i+1==w.size())break;
            int x=number(w[i+1],-1);
            if(x<0)continue;
            ++i;
            if(k=="movetime")fixed=x;
            if(k=="byoyomi"){byo=x;remain=std::max(0,remain);}
            if(k==(p.turn?"wtime":"btime"))remain=x;
            if(k==(p.turn?"winc":"binc"))inc=x;
            if(k=="nodes"){budget.nodes=std::max(1,x);limited=true;}
            if(k=="depth"){budget.depth=std::clamp(x,1,96);limited=true;}
        }
        return true;
    }
    /// 通信とOSの遅延分を残す。加算は次の手で受け取るため上限に加えない。
    void time(Time::time_point begin,int overhead,int ply){
        if(infinite||ponder)return;
        if(fixed<0&&remain<0&&!byo){
            if(limited)return;
            fixed=1000;
        }
        int left=std::max(0,remain);
        int available=fixed>=0?fixed:left+byo;
        int safe=std::max(0,available-std::min(overhead,std::max(6,available/3)));
        int soft=safe,hard=safe;
        if(fixed<0&&left>0){
            int horizon=std::clamp(52-ply/3,18,44);
            int64_t target=int64_t(left)/horizon+byo+int64_t(inc)*9/10;
            soft=std::min<int64_t>(safe,target);
            hard=std::min<int64_t>(safe,target+std::min<int64_t>(target*2,left/8));
        }
        budget.soft=begin+milliseconds(soft);
        budget.hard=begin+milliseconds(hard);
    }
};

void display(const Result& r,Time::time_point begin){
    auto ms=duration_cast<milliseconds>(Time::now()-begin).count();
    std::ostringstream out;
    out<<"info depth "<<r.depth<<" seldepth "<<r.selective<<" time "<<ms
       <<" nodes "<<r.nodes<<" nps "<<r.nodes*1000/std::max<int64_t>(ms,1)<<" score ";
    if(std::abs(r.score)>=Terminal)out<<"mate "<<(r.score>0?Win-r.score:-Win-r.score);
    else out<<"cp "<<r.score;
    out<<" pv";
    for(auto m:r.pv)out<<' '<<name(m);
    send(out.str());
}

/// 読み取りスレッドだけが局面を更新し、探索中は確定済みの局面を参照する。
class Engine {
    Game game;
    Mate mate;
    Book book;
    bool useBook=true;
    int mb=64,overhead=60;
    std::unique_ptr<Search> search;
    std::thread worker;
    std::atomic<bool> stop{false};
    std::mutex control;
    std::condition_variable wake;
    bool silent=false;
    Lines pending;

    void finish(bool discard){
        if(!worker.joinable())return;
        {
            std::lock_guard lock(control);
            silent=discard;
            stop=true;
        }
        wake.notify_all();
        worker.join();
    }
    void ready(){
        if(!search)search=std::make_unique<Search>(mb);
    }
    void tsume(const std::string& amount,Time::time_point begin){
        auto deadline=Time::time_point::max();
        if(amount!="infinite"){
            int ms=number(amount,0);
            deadline=begin+milliseconds(ms-std::min(overhead,ms/4));
        }
        stop=false;
        silent=false;
        worker=std::thread([this,deadline]{
            auto r=mate.solve(game.p,deadline,stop);
            std::string text="checkmate";
            if(r.state==Proof::Escape)text+=" nomate";
            else if(r.state==Proof::Unknown)text+=" timeout";
            else for(auto m:r.pv)text+=" "+name(m);
            std::lock_guard lock(control);
            if(!silent)send(text);
        });
    }
    std::string think(const Request& q,Time::time_point begin,bool normal){
        if(normal&&useBook&&game.past.size()<=48){
            if(auto m=book.probe(game.p)){
                send("info string book "+name(m));
                return "bestmove "+name(m);
            }
        }
        if(normal&&q.budget.soft>begin){
            auto allowance=std::min((q.budget.soft-begin)/17,Time::duration(milliseconds(80)));
            auto proof=mate.solve(game.p,begin+allowance,stop);
            if(proof.state==Proof::Mate){
                int n=int(proof.pv.size());
                display({Win-n,n,n,proof.nodes,proof.pv},begin);
                return "bestmove "+name(proof.pv.front());
            }
        }
        auto answer=search->think(game.p,game.past,q.budget,stop,
            [begin](const Result& r){display(r,begin);});
        std::string text="bestmove "+name(answer.best());
        if(answer.pv.size()>1)text+=" ponder "+name(answer.pv[1]);
        return text;
    }
    void run(const Lines& words,Time::time_point begin){
        finish(true);
        if(words.size()>=3&&words[1]=="mate"){tsume(words[2],begin);return;}
        ready();
        Request q;
        if(!q.read(words,game.p)){
            send("info string invalid searchmoves");
            send("bestmove resign");
            return;
        }
        if(q.ponder)pending=words;
        q.time(begin,overhead,int(game.past.size())-1);
        stop=false;
        silent=false;
        worker=std::thread([this,begin,q]{
            std::string text;
            Moves choices;
            bool normal=!q.infinite&&!q.ponder&&!q.limited&&q.budget.choices.empty();
            if(normal)generate(game.p,choices);
            if(declareWin(game.p)&&q.budget.choices.empty())text="bestmove win";
            else if(choices.n==1)text="bestmove "+name(choices.data[0]);
            else text=think(q,begin,normal);
            std::unique_lock lock(control);
            if(q.ponder||q.infinite)wake.wait(lock,[this]{return stop.load();});
            if(!silent)send(text);
        });
    }
public:
    /// EOFも終了要求として処理し、スレッドを残さない。
    ~Engine(){finish(true);}
    /// コマンドを実行する。終了要求で偽を返す。
    bool accept(const Lines& w){
        auto begin=Time::now();
        auto& cmd=w[0];
        if(cmd=="quit")return false;
        if(cmd=="usi"){
            send("id name Hayate 1.0\nid author OpenAI Codex\n"
                 "option name USI_Hash type spin default 64 min 1 max 1024\n"
                 "option name UseBook type check default true\n"
                 "option name USI_Ponder type check default false\n"
                 "option name MoveOverhead type spin default 60 min 0 max 5000\nusiok");
        }else if(cmd=="go"){
            pending.clear();
            run(w,begin);
        }else if(cmd=="stop"){
            pending.clear();
            finish(false);
        }else if(cmd=="ponderhit"&&!pending.empty()){
            Lines words;
            words.swap(pending);
            std::erase(words,"ponder");
            run(words,begin);
        }else if(cmd=="isready"){
            ready();
            send("readyok");
        }else if(cmd=="position"||cmd=="gameover"||cmd=="usinewgame"||cmd=="setoption"){
            finish(true);
            pending.clear();
            if(cmd=="position"&&!game.load(w))send("info string invalid position");
            if(cmd=="usinewgame"){if(search)search->reset();game=Game();}
            if(cmd=="setoption"&&w.size()>=5&&w[1]=="name"&&w[3]=="value"){
                if(w[2]=="USI_Hash"){
                    int requested=std::clamp(number(w[4],mb),1,1024);
                    if(mb!=requested){mb=requested;search.reset();}
                }
                if(w[2]=="UseBook")useBook=w[4]=="true";
                if(w[2]=="MoveOverhead")overhead=std::clamp(number(w[4],overhead),0,5000);
            }
        }
        return true;
    }
};
}
}

int main(){
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    hayate::Engine engine;
    std::string line;
    while(std::getline(std::cin,line)){
        std::istringstream in(line);
        hayate::Lines w;
        for(std::string s;in>>s;)w.push_back(s);
        if(!w.empty()&&!engine.accept(w))break;
    }
}
