#include "tsume.hpp"
#include <thread>
#include <chrono>
#include <mutex>
#include <atomic>
#include <unordered_map>
#include <charconv>

namespace tk {
using Tick=int64_t;
Tick now(){
    using namespace chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}
void output(const string& s){
    static mutex gate;
    lock_guard guard(gate);cout<<s<<endl;
}
Tick number(string_view v,Tick maxVal=864000000){
    Tick n=0;
    auto [end,ec]=from_chars(v.data(),v.data()+v.size(),n);
    if(ec!=errc()||end!=v.data()+v.size())return 0;
    return clamp<Tick>(n,0,maxVal);
}
/// 本譜と現在局面。入力が最後まで正常なら本体の状態と交換する。
struct Game{Board board=read(initial);Trail past;};
Game setup(istringstream& args){
    string key;args>>key;Game g;
    if(key=="sfen"){
        string sfen,part;
        for(int i=0;i<4;i++){
            if(!(args>>part))throw invalid_argument("SFEN");
            sfen+=part+" ";
        }
        g.board=read(sfen);
    }else if(key!="startpos")throw invalid_argument("局面");
    if(args>>key){
        if(key!="moves")throw invalid_argument("手順");
        while(args>>key){
            auto m=parse(g.board,key);
            if(!m)throw invalid_argument("非合法");
            g.past.push_back(stamp(g.board));g.board=play(g.board,m);
        }
    }
    return g;
}
using Book=unordered_map<U,Move>;
Book library(){
    Book result;
    const char* lines[]={
#include "lines.inc"
    };
    for(auto line:lines){
        Board b=read(initial);istringstream seq(line);
        for(string t;seq>>t;){
            Move m=parse(b,t);
            if(!m)throw invalid_argument(line);
            result.try_emplace(b.hash,m);b=play(b,m);
        }
    }
    return result;
}
constexpr Tick never=1LL<<54;
/// 時計の目標時間、打ち切り時間、解析時の制約。
struct Limits{
    Tick soft=never,hard=never;
    bool wait=false,ponder=false,tsume=false,filter=false,specified=false;
    int depth=90;
    uint64_t nodes=never;
    vector<Move> permitted;
};
Limits limits(istringstream& args,const Game& g,int margin){
    Limits t;Tick time=0,inc=0,period=0,fixed=-1;bool clock=false;
    for(string k,v;args>>k;){
        if(k=="ponder")t.ponder=true;
        else if(k=="infinite")t.wait=true;
        else if(k=="searchmoves"){
            t.filter=true;
            while(args>>v)if(Move m=parse(g.board,v))t.permitted.push_back(m);
        }else if(args>>v){
            Tick n=number(v);
            if(k=="mate"){
                t.tsume=true;
                if(v!="infinite")t.hard=max<Tick>(0,n-10);
                return t;
            }
            if(k=="nodes"){t.specified=true;t.nodes=number(v,never);}
            if(k=="depth"){t.specified=true;t.depth=clamp<Tick>(n,1,90);}
            if(k=="movetime"){clock=true;fixed=n;}
            if(k=="byoyomi"){clock=true;period=n;}
            if(k==(g.board.us?"wtime":"btime")){clock=true;time=n;}
            if(k==(g.board.us?"winc":"binc")){clock=true;inc=n;}
        }
    }
    if(clock&&!t.wait){
        auto safe=[&](Tick n){return max<Tick>(0,n-margin);};
        if(fixed>=0)t.soft=t.hard=safe(fixed);
        else{
            Tick bank=safe(time+period);
            Tick part=time/clamp<Tick>(43-Tick(g.past.size())/5,18,43);
            Tick want=safe(period+inc*4/5+part);
            t.soft=min(bank,max(want,part*2/3));
            t.hard=min(bank,max(t.soft*3,safe(period)));
        }
    }
    return t;
}
/// 入力と探索で共有する時刻と停止フラグ。
struct Signal{atomic<Tick> origin{0};atomic<bool> halt{false};};
string pvText(const Move* line){
    string pv;
    for(int i=0;i<maxPly&&line[i];i++)pv+=" "+notation(line[i]);
    return pv;
}
void run(Search& s,const Game& g,Limits t,Signal& sig,Move book,bool ponderOutput){
    Tick begin=now();
    auto expired=[&](Tick bound){
        Tick start=sig.origin.load();
        return sig.halt||(start&&now()-start>=bound);
    };
    auto finish=[&](string answer){
        while(!sig.halt&&(t.wait||!sig.origin))this_thread::sleep_for(chrono::milliseconds(1));
        output(answer);
    };
    const Board& b=g.board;
    bool regular=t.hard<never&&!t.specified&&!t.filter&&!t.ponder&&!t.wait;
    if(t.tsume){
        Solver solver;
        auto proof=solver.solve(b,81,[&]{return expired(t.hard);});
        string v="checkmate";
        if(sig.halt)finish(v+" timeout");
        else if(proof.empty())finish(v+(solver.refuted?" nomate":" timeout"));
        else{for(auto m:proof)v+=" "+notation(m);finish(v);}
        return;
    }
    if(win(b)){finish("bestmove win");return;}
    Moves legal;generate(b,legal);
    if(!legal.n||(t.filter&&t.permitted.empty())){finish("bestmove resign");return;}
    if(regular&&(legal.n==1||book)){
        finish("bestmove "+notation(legal.n==1?legal.m[0]:book));return;
    }
    Result best;uint64_t extra=0;
    auto info=[&](const Result& r,uint64_t n){
        Tick ms=max<Tick>(1,now()-begin);
        ostringstream str;
        str<<"info depth "<<r.depth<<" time "<<ms<<" nodes "<<n<<" nps "<<1000*n/ms<<" score ";
        if(abs(r.score)>30000)str<<"mate "<<(r.score>0?1:-1)*(mate-abs(r.score));
        else str<<"cp "<<r.score;
        str<<" pv"<<pvText(r.line);
        output(str.str());
    };
    if(regular&&t.soft>=20&&(g.past.size()>42||count(occupied(b))<29||b.hand[b.us][G]||b.hand[b.us][R])){
        Solver solver;
        Tick budget=min<Tick>(62,t.soft/17);
        auto proof=solver.solve(b,13,[&]{return expired(budget);});
        extra=solver.nodes;
        if(!proof.empty()){
            copy(proof.begin(),proof.end(),best.line);
            best.depth=int(proof.size());best.score=mate-best.depth;
            info(best,extra);
        }
    }
    if(!best.depth){
        s.expired=[&]{return expired(t.hard);};
        Move previous=0;int score=0,streak=0;
        s.notify=[&](const Result& result){
            info(result,s.nodes+extra);
            streak=previous==result.line[0]?streak+1:0;
            int change=score-result.score;
            previous=result.line[0];score=result.score;
            Tick target=t.soft;
            if(t.soft<t.hard){
                if(streak<1||change>103)target=t.soft*17/10;
                else if(streak>3)target=t.soft*7/10;
            }
            return expired(target);
        };
        best=decide(s,b,g.past,t.depth,t.nodes,t.permitted);
        s.expired=nullptr;s.notify=nullptr;
    }
    string out="bestmove "+notation(best.line[0]);
    if(ponderOutput&&best.line[1])out+=" ponder "+notation(best.line[1]);
    finish(out);
}
}
int main(){
    using namespace tk;
    init();initEval();initSearch();
    auto e=make_unique<Search>();
    auto book=library();
    int mb=64,margin=52;
    bool use=true,ponder=false,dirty=true;
    Signal sig;thread worker;Game game;
    auto stop=[&]{sig.halt=true;if(worker.joinable())worker.join();};
    auto prepare=[&]{if(dirty){reset(*e,mb);dirty=false;}};
    for(string line;getline(cin,line);){
        istringstream in(line);string key;
        if(!(in>>key))continue;
        if(key=="quit")break;
        if(key=="usi"){
            output("id name Toki 1.0\nid author Toki Project\n"
                   "option name USI_Hash type spin default 64 min 1 max 1024\n"
                   "option name USI_Ponder type check default false\n"
                   "option name UseBook type check default true\n"
                   "option name MoveOverhead type spin default 52 min 0 max 5000\nusiok");
        }else if(key=="isready"){
            if(!worker.joinable())prepare();
            output("readyok");
        }else if(key=="ponderhit"){
            Tick old=0;sig.origin.compare_exchange_strong(old,now());
        }else if(key=="stop"||key=="gameover")stop();
        else if(key=="usinewgame"){
            stop();dirty=true;prepare();game={};
        }else if(key=="setoption"){
            stop();string name,opt,value,v;
            if(in>>name>>opt>>value>>v&&name=="name"&&value=="value"){
                if(opt=="USI_Hash"){mb=max<Tick>(1,number(v,1024));dirty=true;}
                if(opt=="USI_Ponder")ponder=v=="true";
                if(opt=="MoveOverhead")margin=number(v,5000);
                if(opt=="UseBook")use=v=="true";
            }
        }else if(key=="position"){
            stop();
            try{game=setup(in);}catch(const invalid_argument&){output("info string invalid position");}
        }else if(key=="go"){
            Tick at=now();
            stop();prepare();Limits t=limits(in,game,margin);
            sig.origin=t.ponder?0:at;sig.halt=false;
            auto found=book.find(game.board.hash);
            Move preset=use&&found!=book.end()?found->second:0;
            worker=thread(run,ref(*e),cref(game),t,ref(sig),preset,ponder);
        }
    }
    stop();
}
