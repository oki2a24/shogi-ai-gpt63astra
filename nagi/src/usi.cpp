#include "mate.hpp"
#include "search.hpp"
#include <thread>
#include <chrono>
#include <atomic>
#include <sstream>
#include <iostream>
#include <memory>
#include <mutex>
#include <map>
#include <charconv>

using namespace nagi;
namespace {
using Time=int64_t;
Time now(){
    return std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}
void send(const std::string& line){
    static std::mutex guard;
    std::lock_guard hold(guard);
    std::cout<<line<<std::endl;
}
int number(const std::string& token){
    int n;
    auto r=std::from_chars(token.data(),token.data()+token.size(),n);
    if(r.ec!=std::errc{}||r.ptr!=token.data()+token.size()||n<0)
        throw std::invalid_argument("数字");
    return std::min(n,1000000000);
}
struct Options {
    int mb=64,margin=55;
    bool book=true,ponder=false;
};
struct Plan {
    bool endless=false,ponder=false,mate=false,timed=false,restrict=false;
    int depth=80;
    uint64_t nodes=UINT64_MAX;
    Time hard=INT64_MAX/8,target=INT64_MAX/8;
    std::vector<Move> filter;
};
struct Signals {
    std::atomic<bool> halt{false},thinking{false};
    std::atomic<Time> begin{0};
};
Plan request(std::istream& in,const Board& b,int margin){
    Plan p;
    Time balance=0,extra=0,inc=0,fixed=-1;
    bool collecting=false;
    for(std::string token;in>>token;){
        if(token=="infinite") p.endless=true;
        else if(token=="ponder") p.ponder=true;
        else if(token=="searchmoves"){collecting=p.restrict=true;continue;}
        else if(token=="mate"){
            p.mate=true;
            if(in>>token&&token!="infinite"){
                fixed=number(token);p.timed=true;
                margin=std::min(12,margin);
            }
        }else if(token=="movetime"||token=="btime"||token=="wtime"||token=="winc"||
                token=="binc"||token=="byoyomi"||token=="depth"||token=="nodes"||token=="movestogo"){
            std::string word;
            if(!(in>>word)) throw std::invalid_argument("時間");
            int n=number(word);
            if(token=="nodes") p.nodes=n;
            else if(token=="depth") p.depth=std::min(n,88);
            else if(token!="movestogo"){
                p.timed=true;
                if(token=="byoyomi") extra=n;
                if(token=="movetime") fixed=n;
                if(token==(b.turn?"wtime":"btime")) balance=n;
                if(token==(b.turn?"winc":"binc")) inc=n;
            }
        }else if(collecting){
            if(auto m=legal(b,token)) p.filter.push_back(m);
            continue;
        }
        collecting=false;
    }
    if(p.timed&&!p.endless){
        Time cap=fixed>=0?fixed:balance+extra;
        Time room=std::max<Time>(0,cap-margin);
        if(fixed>=0){
            p.hard=room*1000;
            p.target=p.hard*84/100;
        }else{
            int moves=std::clamp(54-b.ply/4,18,52);
            Time goal=balance/moves+extra+inc*4/5;
            if(!inc&&!extra){
                Time reserve=std::max(0,265-b.ply)*2;
                goal=std::max<Time>(0,balance-reserve)/moves;
                room=std::min(room,balance*2/3);
            }
            goal=std::max<Time>(0,goal-std::min<Time>(margin,goal/4));
            p.target=std::min(goal,room)*1000;
            p.hard=std::min(room,goal*3)*1000;
        }
    }
    return p;
}
std::map<Key,Move> repertoire(){
    std::map<Key,Move> book;
    const char* lines[]={
#include "lines.inc"
    };
    for(auto line:lines){
        Board b=parse(initial);
        std::istringstream in(line);
        for(std::string t;in>>t;){
            Move m=legal(b,t);
            if(!m) throw std::invalid_argument(t);
            book.emplace(b.hash,m);
            play(b,m);
        }
    }
    return book;
}
void position(std::istream& in,Board& current,Trail& visits){
    std::string type,sfen,word;
    in>>type;
    if(type=="startpos") sfen=initial;
    else if(type=="sfen"){
        for(int j=0;j<4;j++){
            if(!(in>>word)) throw std::invalid_argument("SFEN");
            sfen+=word+" ";
        }
    }
    Board b=parse(sfen);
    Trail history={{b.hash,bool(checkers(b))}};
    if(in>>word&&word!="moves") throw std::invalid_argument("moves");
    while(in>>word){
        Move m=legal(b,word);
        if(!m) throw std::invalid_argument(word);
        play(b,m);
        history.push_back({b.hash,bool(checkers(b))});
    }
    current=b;
    visits=std::move(history);
}
void work(Search& engine,const Board& b,const Trail& visits,Plan p,const Options opt,
          const std::map<Key,Move>& book,Signals& signals){
    auto elapsed=[&](){return signals.thinking.load()?Time(0):now()-signals.begin.load();};
    auto stop=[&](){return signals.halt.load()||elapsed()>=p.hard;};
    auto emit=[&](const Result& r){
        std::ostringstream line;
        auto ms=elapsed()/1000;
        line<<"info depth "<<r.depth<<" time "<<ms<<" nodes "<<r.used<<" nps "<<r.used*1000/(ms+1)<<" score ";
        if(std::abs(r.score)>29000) line<<"mate "<<(r.score>0?mateValue-r.score:-mateValue-r.score);
        else line<<"cp "<<r.score;
        line<<" pv";
        for(auto m:r.pv) line<<" "<<usi(m);
        send(line.str());
    };
    Proof proof;
    if(p.mate){
        Answer r=proof.solve(b,stop,1150000);
        std::string out="checkmate";
        if(r.status<=0) out+=r.status?" nomate":" timeout";
        for(auto m:r.moves) out+=" "+usi(m);
        send(out);
        return;
    }
    bool clock=p.timed&&!p.restrict&&!p.endless&&p.nodes==UINT64_MAX&&p.depth==80&&!p.ponder;
    Moves list;
    generate(b,list);
    std::string answer;
    if(!p.restrict&&declareWin(b)) answer="win";
    else if(!list.n||(p.restrict&&p.filter.empty())) answer="resign";
    else if(clock&&list.n==1) answer=usi(list.m[0]);
    else if(clock&&opt.book&&b.ply<=36&&book.count(b.hash)) answer=usi(book.at(b.hash));
    else{
        Result r;
        if(clock&&p.target>30000&&b.ply>12){
            auto deadline=std::min<Time>(p.target/14,90000);
            auto a=proof.solve(b,[&](){return signals.halt.load()||elapsed()>=deadline;},160000);
            if(a.status>0){
                int length=int(a.moves.size());
                r={mateValue-length,length,a.nodes,a.moves};
                emit(r);
            }
        }
        if(r.pv.empty()){
            Limit l;
            l.stop=stop;l.depth=p.depth;l.nodes=p.nodes;
            l.done=[&](int stable,int change){
                int percent=stable>=4&&std::abs(change)<65?82:change< -100?125:105;
                return stop()||(p.timed&&!p.endless&&elapsed()>=p.target/100*percent);
            };
            r=engine.run(b,visits,l,p.filter,emit);
        }
        answer=r.pv.empty()?"resign":usi(r.pv[0]);
        if(opt.ponder&&r.pv.size()>1) answer+=" ponder "+usi(r.pv[1]);
    }
    while((p.endless||signals.thinking.load())&&!signals.halt.load())
        std::this_thread::sleep_for(std::chrono::microseconds(200));
    send("bestmove "+answer);
}
}
int main(){
    Options opt;
    auto book=repertoire();
    Board b=parse(initial);
    Trail visits={{b.hash,false}};
    Signals signals;
    std::unique_ptr<Search> engine;
    std::thread worker;
    auto join=[&](){signals.halt=true;if(worker.joinable()) worker.join();};
    auto ensure=[&](){if(!engine) engine=std::make_unique<Search>(opt.mb);};
    for(std::string line;std::getline(std::cin,line);){
        std::istringstream in(line);
        std::string cmd;
        if(!(in>>cmd)) continue;
        if(cmd=="quit") break;
        try{
            if(cmd=="usi"){
                send("id name Nagi 1.0\nid author Nagi Project\n"
                     "option name USI_Hash type spin default 64 min 1 max 512\n"
                     "option name USI_Ponder type check default false\n"
                     "option name MoveOverhead type spin default 55 min 1 max 5000\n"
                     "option name UseBook type check default true\nusiok");
            }else if(cmd=="ponderhit"){
                signals.begin=now();
                signals.thinking=false;
            }else if(cmd=="isready"){
                ensure();send("readyok");
            }else if(cmd=="stop"||cmd=="gameover") join();
            else if(cmd=="setoption"){
                join();
                std::string name,value,token;
                if(!(in>>token>>name>>token>>value)) continue;
                if(name=="USI_Hash"){
                    int mb=std::clamp(number(value),1,512);
                    if(mb!=opt.mb) engine.reset();
                    opt.mb=mb;
                }else if(name=="USI_Ponder") opt.ponder=value=="true";
                else if(name=="UseBook") opt.book=value=="true";
                else if(name=="MoveOverhead") opt.margin=std::clamp(number(value),1,5000);
            }else if(cmd=="usinewgame"){
                join();ensure();engine->reset();
                b=parse(initial);visits={{b.hash,false}};
            }else if(cmd=="position"){
                join();position(in,b,visits);
            }else if(cmd=="go"){
                join();
                signals.begin=now();
                Plan plan=request(in,b,opt.margin);
                ensure();
                signals.thinking=plan.ponder;
                signals.halt=false;
                worker=std::thread(work,std::ref(*engine),std::cref(b),std::cref(visits),plan,opt,
                                   std::cref(book),std::ref(signals));
            }
        }catch(const std::exception&){
            send("info string invalid "+cmd);
            if(cmd=="go") send("bestmove resign");
        }
    }
    join();
}
