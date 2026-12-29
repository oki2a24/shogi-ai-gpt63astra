#include "tree.hpp"
#include "proof.hpp"
#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>
#include <unordered_map>
namespace mio {
using Clock=std::chrono::steady_clock;
using Tick=long long;
Tick now(){return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count();}
std::mutex output;
void say(const std::string& s){
    std::lock_guard guard(output);
    std::cout<<s<<std::endl;
}
std::unordered_map<U,Move> book;
void loadBook(){
    const char* lines[]={
#include "routes.inc"
    };
    for(auto path:lines){
        Pos p=parse(initial);std::istringstream in(path);
        for(std::string s;in>>s;){
            Move m=readMove(p,s);
            if(!m)throw std::logic_error(s);
            book.emplace(p.key,m);
            p=next(p,m);
        }
    }
}
/// 局面設定の確定前に全手の合法性と履歴を確認する。
struct Match{Pos p;Path prefix;int ply=1;};
Match position(std::istringstream& in){
    Match g{};std::string a,b,c,d,s;
    in>>s;
    if(s=="startpos")g.p=parse(initial);
    else if(s=="sfen"&&in>>a>>b>>c>>d){
        g.p=parse(a+" "+b+" "+c+" "+d);
        g.ply=std::min(std::stoi(d),100000);
    }else throw std::invalid_argument("position");
    if(in>>s){
        if(s!="moves")throw std::invalid_argument("moves");
        while(in>>s){
            Move m=readMove(g.p,s);
            if(!m)throw std::invalid_argument(s);
            g.prefix.push_back({g.p.key,bool(checks(g.p))});
            g.p=next(g.p,m);++g.ply;
        }
    }
    return g;
}
/// 設定は探索を開始した時点のものを使用する。
struct Options{int hash=64,margin=55;bool useBook=true,ponder=false;};
/// hard は上限、aim は反復の継続判断に使う目標。単位はミリ秒。
struct Task{
    int depth=88;Tick nodes=1LL<<60,aim=0,hard=0;
    bool wait=false,predict=false,tsume=false,timed=false,limited=false,filter=false;
    std::vector<Move> only;
};
Task command(std::istringstream& in,const Match& g,int margin){
    Task t;Tick remain=0,byo=0,inc=0,fix=-1;
    int c=g.p.turn;
    for(std::string s;in>>s;){
        if(s=="searchmoves"){
            t.filter=true;continue;
        }
        if(s=="ponder"){t.predict=true;continue;}
        if(s=="infinite"){t.wait=true;continue;}
        if(s=="mate"){
            t.tsume=true;std::string n;in>>n;
            t.hard=n=="infinite"?3600000:std::max(1LL,std::stoll(n));
            t.timed=true;return t;
        }
        if(s=="depth"||s=="nodes"||s=="movetime"||s=="byoyomi"||s=="btime"
            ||s=="wtime"||s=="binc"||s=="winc"||s=="mateply"){
            Tick v;
            if(!(in>>v))throw std::invalid_argument(s);
            v=std::clamp(v,0LL,100000000000LL);
            if(s=="depth"){t.depth=int(std::clamp(v,1LL,88LL));t.limited=true;}
            else if(s=="nodes"){t.nodes=std::max(1LL,v);t.limited=true;}
            else{
                t.timed=true;
                if(s=="movetime")fix=v;
                if(s=="byoyomi")byo=v;
                if(s==(c?"wtime":"btime"))remain=v;
                if(s==(c?"winc":"binc"))inc=v;
            }
        }else if(t.filter){
            Move m=readMove(g.p,s);
            if(m)t.only.push_back(m);
        }
    }
    if(t.wait)t.timed=false;
    if(!t.timed)return t;
    Tick cash=fix>=0?fix:remain+byo;
    Tick safe=std::max(0LL,cash-std::min<Tick>(margin,std::max(8LL,cash*2/3)));
    if(fix>=0){t.hard=safe;t.aim=safe*92/100;return t;}
    int count=std::clamp(58-g.ply/4,17,55);
    if(!inc&&!byo){
        safe-=std::min(safe*2/3,5LL*std::max(1,(280-g.ply)/2));
    }
    t.aim=std::min(safe,(inc+byo)*4/5+safe/count);
    t.hard=std::min(safe,t.aim*3+3);
    return t;
}
/// 予測中は時刻を進めず、的中通知で予算を新しく計る。
struct Signal{std::atomic<bool> cancel{},predict{};std::atomic<Tick> begin{};};
std::string variation(const auto& seq){
    std::string s;
    for(Move m:seq){if(!m)break;s+=" "+usi(m);}
    return s;
}
void play(Engine& e,const Match& g,Options opt,Task t,Signal& sig){
    auto spent=[&](){return now()-sig.begin.load();};
    auto out=[&](){return sig.cancel||(t.timed&&!sig.predict&&spent()>=t.hard);};
    auto reply=[&](std::string choice){
        while(!sig.cancel&&(sig.predict||t.wait))std::this_thread::sleep_for(std::chrono::milliseconds(1));
        say("bestmove "+choice);
    };
    const Pos& p=g.p;
    if(t.tsume){
        auto ans=solve(p,out);
        say(ans.status>0?"checkmate"+variation(ans.pv):ans.status<0?"checkmate nomate":"checkmate timeout");
        return;
    }
    if(declaration(p)&&!t.filter){reply("win");return;}
    Moves legal;generate(p,legal);
    if(!legal.n||(t.filter&&t.only.empty())){reply("resign");return;}
    if(t.timed&&!t.limited&&!t.predict&&!t.filter){
        if(legal.n==1){reply(usi(legal.a[0]));return;}
        if(opt.useBook&&book.count(p.key)){
            Move m=book.at(p.key);
            if(std::find(legal.a,legal.a+legal.n,m)!=legal.a+legal.n){reply(usi(m));return;}
        }
        if(g.ply>12&&t.hard>=25){
            Tick allowance=std::min(80LL,t.aim/14);
            auto ans=solve(p,[&](){return out()||spent()>=allowance;},100000);
            if(ans.status>0){
                say("info depth "+std::to_string(ans.pv.size())+" score mate "+std::to_string(ans.pv.size())
                    +" nodes "+std::to_string(ans.visits)+" pv"+variation(ans.pv));
                reply(usi(ans.pv.front()));return;
            }
        }
    }
    Move previous=0;int stable=0,last=0;
    e.done=out;
    e.report=[&](const Result& r){
        std::ostringstream stream;
        Tick ms=std::max(0LL,spent());
        stream<<"info depth "<<r.depth<<" score ";
        if(abs(r.score)>29000)stream<<"mate "<<(r.score>0?mate-r.score:-mate-r.score);
        else stream<<"cp "<<r.score;
        stream<<" nodes "<<e.nodes<<" time "<<ms<<" nps "<<1000*e.nodes/std::max(1LL,ms)
            <<" pv"<<variation(r.pv);
        say(stream.str());
        stable=r.pv[0]==previous?stable+1:0;previous=r.pv[0];
        int factor=last-r.score>110?155:stable>=4?68:94;last=r.score;
        return t.timed&&!sig.predict&&ms*100>=t.aim*factor;
    };
    auto r=think(e,p,g.prefix,t.depth,t.nodes,t.only);
    e.done={};e.report={};
    std::string best=usi(r.pv[0]);
    if(opt.ponder&&r.pv[1])best+=" ponder "+usi(r.pv[1]);
    reply(best);
}
}
int main(){
    using namespace mio;
    init();prepare();reductions();loadBook();
    auto e=std::make_unique<Engine>();
    Signal signal;
    std::thread worker;
    Match game{parse(initial),{}};
    Options opt;
    int allocated=0;
    auto stop=[&](){signal.cancel=true;if(worker.joinable())worker.join();};
    auto ready=[&](){
        if(allocated!=opt.hash){reset(*e,opt.hash);allocated=opt.hash;}
    };
    for(std::string line;std::getline(std::cin,line);){
        std::istringstream in(line);std::string op;
        if(!(in>>op))continue;
        try{
            if(op=="usi")say("id name Mio 1.0\nid author Codex\n"
                "option name USI_Hash type spin default 64 min 1 max 512\n"
                "option name USI_Ponder type check default false\n"
                "option name UseBook type check default true\n"
                "option name MoveOverhead type spin default 55 min 0 max 5000\nusiok");
            else if(op=="isready"){
                if(!worker.joinable())ready();
                say("readyok");
            }else if(op=="ponderhit"){
                if(signal.predict){signal.begin=now();signal.predict=false;}
            }else if(op=="quit")break;
            else if(op=="stop"||op=="gameover")stop();
            else if(op=="usinewgame"){stop();allocated=0;ready();}
            else if(op=="setoption"){
                std::string x,k,v;in>>x>>k>>x>>v;
                if(k=="USI_Hash")opt.hash=std::clamp(std::stoi(v),1,512);
                if(k=="MoveOverhead")opt.margin=std::clamp(std::stoi(v),0,5000);
                if(k=="UseBook")opt.useBook=v=="true";
                if(k=="USI_Ponder")opt.ponder=v=="true";
            }else if(op=="position"){
                stop();game=position(in);
            }else if(op=="go"){
                stop();signal.begin=now();ready();
                auto task=command(in,game,opt.margin);
                signal.predict=task.predict;signal.cancel=false;
                worker=std::thread(play,std::ref(*e),std::cref(game),opt,task,std::ref(signal));
            }
        }catch(const std::exception&){
            say("info string invalid "+op);
            if(op=="go")say("bestmove resign");
        }
    }
    stop();
}
