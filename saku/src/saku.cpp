#include "mate.hpp"
#include <atomic>
#include <chrono>
#include <thread>
#include <mutex>
#include <charconv>
#include <unordered_map>

namespace sa {
using Time=int64_t;
Time now(){
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}
void send(const std::string& msg){
    static std::mutex out;
    std::lock_guard lock(out);
    std::cout<<msg<<std::endl;
}
Time integer(std::string_view w,Time cap){
    Time n=0;
    auto end=w.data()+w.size();
    auto [ptr,error]=std::from_chars(w.data(),end,n);
    if(error!=std::errc()||ptr!=end)return 0;
    return std::clamp<Time>(n,0,cap);
}
using Library=std::unordered_map<U,Move>;
Library buildBook(){
    Library lib;
    constexpr const char* lines[]={
#include "openings.inc"
    };
    for(auto row:lines){
        Board b=load(flat);
        std::istringstream words(row);
        for(std::string m;words>>m;){
            Move a=lookup(b,m);
            if(!a)throw std::invalid_argument(m);
            lib.try_emplace(b.id,a);
            b=moved(b,a);
        }
    }
    return lib;
}
/// 直前までの局面鍵と現在局面を一括で置き換える。
struct Record{History chain;Board current;};
Record position(std::istringstream& line){
    std::string format,input,word;
    line>>format;
    if(format=="startpos")input=flat;
    if(format=="sfen")for(int i=0;i<4;i++){
        if(!(line>>word))throw std::invalid_argument("局面");
        input+=word+" ";
    }
    Record result{{},load(input)};
    if(line>>word){
        if(word!="moves")throw std::invalid_argument("手順");
        while(line>>word){
            auto m=lookup(result.current,word);
            if(!m)throw std::invalid_argument("非合法手");
            result.chain.push_back(mark(result.current));
            result.current=moved(result.current,m);
        }
    }
    return result;
}
/// 時計の上限と反復の目安。時計の明示的なゼロと未指定を別に扱う。
struct Limits{
    bool wait=false,ponder=false,puzzle=false,clock=false,analysis=false,restricted=false;
    int depth=88;
    Time hard=0,soft=0,nodes=1LL<<54;
    std::vector<Move> candidates;
};
Limits readLimits(std::istringstream& args,const Record& game,int overhead){
    Limits p;
    const Board& b=game.current;
    Time remain=0,inc=0,period=0,fixed=-1;
    for(std::string key,val;args>>key;){
        if(key=="ponder")p.ponder=true;
        else if(key=="infinite")p.wait=true;
        else if(key=="searchmoves"){
            p.restricted=true;
            while(args>>val){
                auto m=lookup(b,val);
                auto& list=p.candidates;
                if(m&&std::find(list.begin(),list.end(),m)==list.end())list.push_back(m);
            }
        }else if(args>>val){
            auto v=integer(val,864000000);
            if(key=="mate"){
                p.puzzle=true;p.clock=val!="infinite";p.hard=std::max<Time>(0,v-10);
                return p;
            }else if(key=="depth"){
                p.depth=std::clamp<Time>(v,1,90);p.analysis=true;
            }else if(key=="nodes"){
                p.nodes=std::max<Time>(1,integer(val,1LL<<54));p.analysis=true;
            }else if(key=="movetime"){fixed=v;p.clock=true;}
            else if(key=="byoyomi"){period=v;p.clock=true;}
            else if(key==(b.turn?"wtime":"btime")){remain=v;p.clock=true;}
            else if(key==(b.turn?"winc":"binc")){inc=v;p.clock=true;}
        }
    }
    if(p.wait)p.clock=false;
    if(p.clock){
        if(fixed>=0)p.hard=p.soft=std::max<Time>(0,fixed-overhead);
        else{
            Time supply=remain+period;
            Time safe=std::max<Time>(0,supply-std::min<Time>(overhead,supply/2+3));
            Time regular=std::max((inc+period)*45/100,inc+period-overhead);
            int moves=std::clamp(42-int(game.chain.size()/4),19,42);
            Time share=remain/moves;
            p.soft=std::min(safe,regular+share);
            p.hard=std::min(safe,regular+3*share);
        }
    }
    return p;
}
/// stop と ponderhit だけを受け渡す。着手や履歴は探索中に変更しない。
struct Sync {
    std::atomic<bool> cancelled{false};
    std::atomic<Time> origin{0};
};
void run(Engine& engine,const Record& game,Sync& sync,Limits p,Move preset,bool prediction){
    Time begin=now();
    auto over=[&](Time ms){
        Time at=sync.origin.load();
        return sync.cancelled||(at&&p.clock&&now()-at>=ms);
    };
    auto respond=[&](std::string answer){
        while(!sync.cancelled&&(p.wait||!sync.origin))
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        send(answer);
    };
    auto& b=game.current;
    if(p.puzzle){
        MateTree tree;
        tree.stop=[&]{return over(p.hard);};
        std::vector<Move> line;
        int code=prove(tree,b,63,line);
        std::string msg="checkmate";
        if(code==1)for(auto m:line)msg+=" "+usi(m);
        else msg+=code==0?" nomate":" timeout";
        respond(msg);
        return;
    }
    if(p.restricted&&p.candidates.empty()){respond("bestmove resign");return;}
    if(!p.restricted&&declare(b)){respond("bestmove win");return;}
    Batch legal;generate(b,legal);
    if(!legal.n){respond("bestmove resign");return;}
    bool match=p.clock&&!p.analysis&&!p.restricted&&!p.ponder;
    if(match&&(preset||legal.n==1)){
        respond("bestmove "+usi(preset?preset:legal.m[0]));return;
    }
    auto info=[&](const Analysis& a,Time nodes){
        Time ms=std::max<Time>(1,now()-begin);
        std::ostringstream out;
        out<<"info depth "<<a.depth<<" nodes "<<nodes<<" time "<<ms<<" nps "<<1000*nodes/ms<<" score ";
        if(abs(a.score)>30000)out<<"mate "<<(a.score<0?-1:1)*(mate-abs(a.score));
        else out<<"cp "<<a.score;
        out<<" pv";
        for(Move m:a.pv){if(!m)break;out<<" "<<usi(m);}
        send(out.str());
    };
    Analysis answer;
    int mateNodes=0;
    if(match&&p.soft>=18&&(game.chain.size()>=36||b.held[pc(G,b.turn)]||
              b.held[pc(R,b.turn)]||b.held[pc(B,b.turn)]||len(all(b))<=16)){
        MateTree tree;
        tree.capacity=90000;
        tree.stop=[&]{return over(std::clamp<Time>(p.soft/18,1,52));};
        std::vector<Move> result;
        if(prove(tree,b,13,result)==1){
            answer.depth=int(result.size());answer.score=mate-answer.depth;
            std::copy(result.begin(),result.end(),answer.pv.begin());
            info(answer,tree.nodes);
        }
        mateNodes=tree.nodes;
    }
    if(!answer.depth){
        Move old=0;
        int stable=0,lastScore=0;
        engine.halt=[&]{return over(p.hard);};
        engine.completed=[&](const Analysis& a){
            info(a,engine.nodes+mateNodes);
            stable=old==a.pv[0]?stable+1:0;
            bool danger=a.score<lastScore-93;
            lastScore=a.score;old=a.pv[0];
            Time target=p.soft;
            if(p.soft<p.hard){
                if(danger||!stable)target=target*8/5;
                else if(stable>=4)target=target*2/3;
            }
            return over(std::min(target,p.hard));
        };
        answer=think(engine,b,game.chain,p.depth,p.nodes,p.candidates);
        engine.halt={};engine.completed={};
    }
    std::string msg="bestmove "+usi(answer.pv[0]);
    if(prediction&&answer.pv[1])msg+=" ponder "+usi(answer.pv[1]);
    respond(msg);
}
}
int main(){
    using namespace sa;
    initBoard();initValue();initEngine();
    auto book=buildBook();
    auto engine=std::make_unique<Engine>();
    Record game{{},load(flat)};
    int hash=64,margin=58;
    bool enabled=true,ponder=false,dirty=true;
    std::thread worker;
    Sync sync;
    auto stop=[&]{
        sync.cancelled=true;
        if(worker.joinable())worker.join();
    };
    auto ready=[&]{if(dirty){reset(*engine,hash);dirty=false;}};
    for(std::string line;std::getline(std::cin,line);){
        std::istringstream args(line);
        std::string key;
        if(!(args>>key))continue;
        if(key=="quit")break;
        if(key=="usi"){
            send("id name Saku 1.0\nid author Saku Project\n"
                 "option name USI_Hash type spin default 64 min 1 max 1024\n"
                 "option name MoveOverhead type spin default 58 min 0 max 5000\n"
                 "option name USI_Ponder type check default false\n"
                 "option name UseBook type check default true\nusiok");
        }else if(key=="isready"){
            if(!worker.joinable())ready();
            send("readyok");
        }else if(key=="ponderhit"){
            Time initial=0;sync.origin.compare_exchange_strong(initial,now());
        }else if(key=="stop"||key=="gameover")stop();
        else if(key=="setoption"){
            stop();
            std::string name,opt,value,arg;
            if(args>>name>>opt>>value>>arg&&name=="name"&&value=="value"){
                if(opt=="USI_Hash"){hash=std::max<Time>(1,integer(arg,1024));dirty=true;}
                if(opt=="MoveOverhead")margin=integer(arg,5000);
                if(opt=="UseBook")enabled=arg=="true";
                if(opt=="USI_Ponder")ponder=arg=="true";
            }
        }else if(key=="usinewgame"){
            stop();dirty=true;ready();game={{},load(flat)};
        }else if(key=="position"){
            stop();
            try{game=position(args);}
            catch(const std::invalid_argument&){send("info string invalid position");}
        }else if(key=="go"){
            Time at=now();
            stop();
            auto p=readLimits(args,game,margin);
            ready();
            auto it=book.find(game.current.id);
            Move preset=enabled&&it!=book.end()?it->second:0;
            sync.origin=p.ponder?0:at;sync.cancelled=false;
            worker=std::thread(run,std::ref(*engine),std::cref(game),std::ref(sync),p,preset,ponder);
        }
    }
    stop();
}
