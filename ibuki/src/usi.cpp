#include "search.hpp"
#include "mate.hpp"
#include <atomic>
#include <chrono>
#include <iostream>
#include <map>
#include <mutex>
#include <sstream>
#include <thread>

using namespace ibuki;
namespace {
using Millis=long long;
Millis now(){
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}
std::mutex output;
void send(const std::string& message){
    std::lock_guard guard(output);
    std::cout<<message<<std::endl;
}
int number(std::istringstream& s){
    long long n=0;
    if(!(s>>n)) return 0;
    return int(std::clamp(n,0LL,1000000000LL));
}
std::map<U64,Move> opening(){
    const char* variations[]={
#include "book.inc"
    };
    std::map<U64,Move> table;
    for(auto line:variations){
        Board b=parse(start);
        std::istringstream input(line);
        for(std::string word;input>>word;){
            Move m=find(b,word);
            if(!m) throw std::logic_error("定跡の反則手 "+word);
            table.emplace(b.key,m);
            b=play(b,m);
        }
    }
    return table;
}
/// 途中まで読めた棋譜は採用しない。履歴に現局面は含めない。
struct Game{
    Board b=parse(start);
    History past;
    int ply=1;
    /// SFENまたは平手を読み、各手を合法手と照合する。
    void read(std::istringstream& in){
        std::string token;
        in>>token;
        if(token=="sfen"){
            std::string x,y,z,n;in>>x>>y>>z>>n;
            b=parse(x+" "+y+" "+z+" "+n);ply=std::min(1000000,std::stoi(n));
        }else if(token!="startpos") throw std::invalid_argument("開始局面");
        if(in>>token){
            if(token!="moves") throw std::invalid_argument("棋譜開始");
            while(in>>token){
                Move m=find(b,token);
                if(!m) throw std::invalid_argument("着手");
                past.push_back({b.key,bool(checkers(b))});
                b=play(b,m);++ply;
            }
        }
    }
};
/// 通信余裕を除いた予算と停止条件。予測中はまだ計時しない。
struct Request{
    int soft=0,hard=0,depth=80;
    U64 nodes=~U64(0);
    bool infinite=false,ponder=false,mate=false,timed=false,analysis=false,limited=false;
    std::vector<Move> root;
    /// 手番の残高だけを取り出し、加算分は目安に限って使う。
    Request(std::istringstream& input,const Game& game,int overhead){
        int remaining=0,extra=0,inc=0,fixed=-1,c=game.b.turn;
        std::string token;
        while(input>>token){
            if(token=="infinite") infinite=true;
            else if(token=="ponder") ponder=true;
            else if(token=="depth"){analysis=true;depth=std::clamp(number(input),1,80);}
            else if(token=="nodes"){analysis=true;nodes=number(input);}
            else if(token=="movetime"){timed=true;fixed=number(input);}
            else if(token=="byoyomi"){timed=true;extra=number(input);}
            else if(token=="btime"||token=="wtime"){
                timed=true;int n=number(input);
                if((token=="wtime")==c) remaining=n;
            }else if(token=="binc"||token=="winc"){
                timed=true;int n=number(input);
                if((token=="winc")==c) inc=n;
            }else if(token=="mate"){
                mate=true;
                std::string n;input>>n;
                if(n!="infinite"){
                    std::istringstream v(n);
                    timed=true;fixed=number(v);
                }
            }else if(token=="searchmoves"){
                limited=true;
                while(input>>token){
                    Move m=find(game.b,token);
                    if(m&&std::find(root.begin(),root.end(),m)==root.end()) root.push_back(m);
                }
            }
        }
        if(infinite) timed=false;
        if(!timed) return;
        if(fixed>=0){
            soft=hard=std::max(0,fixed-(mate?std::min(15,overhead):overhead));
            return;
        }
        int available=std::max(0,remaining+extra-overhead);
        int turns=std::clamp((150-game.ply)/2+12,16,55);
        int reserve=0;
        if(!inc&&!extra){
            reserve=std::min(remaining/3*2,std::max(0,270-game.ply)*2);
            turns=std::max(turns,30);
        }
        int share=std::max(0,remaining-reserve)/turns;
        int bonus=std::max(0,extra-overhead)+inc*3LL/4;
        soft=std::min(available,share+bonus);
        hard=std::min(available,share*3+bonus);
    }
};

std::string movesText(const std::vector<Move>& line){
    std::string s;
    for(Move m:line) s+=" "+usi(m);
    return s;
}

/// 通信スレッドが局面を所有し、思考中は停止フラグと計時起点だけを変更する。
class Protocol{
    std::map<U64,Move> book=opening();
    Game game;
    int hash=64,overhead=52;
    bool useBook=true,showPonder=false;
    std::unique_ptr<Search> search;
    std::atomic<bool> cancelled=false;
    std::atomic<Millis> origin=0;
    std::thread job;

    void finish(){
        cancelled=true;
        if(job.joinable()) job.join();
    }
    void init(){
        if(!search) search=std::make_unique<Search>(hash);
    }
    void think(const Request& r){
        const Board& b=game.b;
        Millis begin=now();
        auto expired=[&](int budget){
            auto base=origin.load();
            return cancelled.load()||(r.timed&&base&&now()-base>=budget);
        };
        auto report=[&](const Result& best){
            Millis elapsed=now()-begin;
            std::ostringstream msg;
            int v=best.score;
            msg<<"info depth "<<best.depth<<" score ";
            if(std::abs(v)>30000) msg<<"mate "<<(v<0?-1:1)*(Mate-std::abs(v));
            else msg<<"cp "<<v;
            msg<<" nodes "<<best.nodes<<" time "<<elapsed<<" nps "
               <<best.nodes*1000/std::max(1LL,elapsed)<<" pv"<<movesText(best.line);
            send(msg.str());
            return expired(r.soft);
        };
        if(r.mate){
            auto result=solve(b,[&]{return expired(r.hard);},1300000);
            if(result.state==Yes) send("checkmate"+movesText(result.line));
            else send(result.state==No?"checkmate nomate":"checkmate timeout");
            return;
        }
        auto answer=[&](const std::string& best){
            while(!cancelled&&(r.infinite||!origin.load())) std::this_thread::sleep_for(std::chrono::milliseconds(1));
            send("bestmove "+best);
        };
        if(!r.limited&&declare(b)) return answer("win");
        Moves list;generate(b,list);
        if(!list.n||(r.limited&&r.root.empty())) return answer("resign");
        if(!r.analysis&&r.timed&&!r.limited&&!r.ponder){
            if(list.n==1) return answer(usi(list.v[0]));
            if(useBook&&game.ply<41){
                auto it=book.find(b.key);
                if(it!=book.end()&&std::find(list.begin(),list.end(),it->second)!=list.end())
                    return answer(usi(it->second));
            }
            if(r.soft>=20){
                auto proof=solve(b,[&]{return expired(std::min(100,r.soft/14));},170000);
                if(proof.state==Yes){
                    int n=int(proof.line.size());
                    report({Mate-n,n,U64(proof.nodes),proof.line});
                    return answer(usi(proof.line[0]));
                }
            }
        }
        Limits l{r.nodes,r.depth,[&]{return expired(r.hard);},report};
        Result best=search->run(b,game.past,l,r.root);
        std::string choice=usi(best.line[0]);
        if(showPonder&&best.line.size()>1) choice+=" ponder "+usi(best.line[1]);
        answer(choice);
    }

public:
    /// USIの一行を処理し、終了指示では思考完了まで待つ。
    bool accept(const std::string& line){
        std::istringstream in(line);
        std::string cmd;in>>cmd;
        if(cmd=="usi"){
            send("id name Ibuki 1.0\nid author Codex\n"
                 "option name USI_Hash type spin default 64 min 1 max 512\n"
                 "option name USI_Ponder type check default false\n"
                 "option name UseBook type check default true\n"
                 "option name MoveOverhead type spin default 52 min 1 max 5000\nusiok");
        }else if(cmd=="isready"){
            init();send("readyok");
        }else if(cmd=="setoption"){
            finish();
            std::string word,key,val;in>>word>>key>>word;
            if(key=="USI_Hash"){hash=std::clamp(number(in),1,512);search.reset();}
            if(key=="MoveOverhead") overhead=std::clamp(number(in),1,5000);
            if(key=="USI_Ponder"&&in>>val) showPonder=(val=="true");
            if(key=="UseBook"&&in>>val) useBook=(val=="true");
        }else if(cmd=="usinewgame"){
            finish();game={};search.reset();init();
        }else if(cmd=="position"){
            finish();
            try{
                Game next;next.read(in);game=std::move(next);
            }catch(const std::exception&){send("info string invalid position");}
        }else if(cmd=="go"){
            finish();
            Request r(in,game,overhead);
            origin=r.ponder?0:now();
            init();cancelled=false;
            job=std::thread([this,r]{think(r);});
        }else if(cmd=="ponderhit"){
            if(!origin.load()) origin=now();
        }else if(cmd=="stop"||cmd=="gameover"||cmd=="quit") finish();
        return cmd!="quit";
    }
    /// 標準入力が閉じられたときにも確実に合流する。
    ~Protocol(){finish();}
};
}
int main(){
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    Protocol engine;
    for(std::string line;std::getline(std::cin,line);)
        if(!engine.accept(line)) break;
}
