#include "solve.h"
#include <atomic>
#include <thread>
#include <chrono>
#include <mutex>
#include <iostream>
#include <charconv>
#include <unordered_map>
namespace hibiki {
using Ms=int64_t;
Ms tick(){
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}
std::mutex output;
void emit(const std::string& text){
    std::lock_guard guard(output);
    std::cout<<text<<std::endl;
}
Ms number(const std::string& text,Ms upper){
    Ms n=0;
    auto end=text.data()+text.size();
    auto parsed=std::from_chars(text.data(),end,n);
    return parsed.ec==std::errc{}&&parsed.ptr==end?std::clamp<Ms>(n,0,upper):0;
}
/// 短い自作の分岐を起動時に検査し、盤面と持駒、手番をキーとする。
std::unordered_map<Key,Action> opening(){
    std::unordered_map<Key,Action> map;
    for(auto line:{
        "7g7f 8c8d 2g2f 8d8e 7i7h 4a3b 2f2e 3c3d 8h2b+ 3a2b 7h7g 7a7b 3i3h",
        "7g7f 3c3d 2g2f 4c4d 4i5h 8b4b 5i6h 3a3b 5g5f",
        "7g7f 3c3d 2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 2e2d 2c2d 2h2d",
        "2g2f 8c8d 2f2e 8d8e 6i7h 4a3b 2e2d 2c2d 2h2d P*2c 2d2f 7a7b",
        "2g2f 8c8d 7g7f 8d8e 7i7h 4a3b",
        "7g7f 8c8d 6g6f 3c3d 7i7h 7a6b",
        "7g7f 3c3d 7f7e 8c8d 2h7h"
    }){
        State s=decode(start);
        std::istringstream input(line);
        for(std::string text;input>>text;){
            Action m=legalMove(s,text);
            if(!m)throw std::invalid_argument(text);
            map.emplace(s.hash,m);
            s=play(s,m);
        }
    }
    return map;
}
/// position は履歴を一括確定し、不正な着手があれば元の局面を保つ。
struct Game{State state;Trail before;};
Game parse(std::istringstream& in){
    std::string type,word,sfen;
    in>>type;
    if(type=="startpos")sfen=start;
    else if(type=="sfen"){
        for(int i=0;i<4;i++){
            if(!(in>>word))throw std::invalid_argument("position");
            sfen+=word+" ";
        }
    }
    Game g{decode(sfen),{}};
    if(in>>word){
        if(word!="moves")throw std::invalid_argument("moves");
        while(in>>word){
            Action a=legalMove(g.state,word);
            if(!a)throw std::invalid_argument(word);
            g.before.push_back({g.state.hash,bool(checkers(g.state))});
            g.state=play(g.state,a);
        }
    }
    return g;
}
/// 時間指定の有無と残り時間0を区別する。
struct Task{
    bool ponder=false,wait=false,mate=false,limited=false,restricted=false,analysis=false;
    Ms hard=0,target=0,nodes=1LL<<55;
    int depth=85;
    Route roots;
};
Task request(std::istringstream& in,const Game& g,int margin){
    Task t;
    std::string token,value;
    Ms bank=0,extra=0,inc=0,fixed=-1;
    while(in>>token){
        if(token=="infinite")t.wait=true;
        else if(token=="ponder")t.ponder=true;
        else if(token=="searchmoves"){
            t.restricted=true;
            while(in>>value){
                Action a=legalMove(g.state,value);
                if(a&&std::find(t.roots.begin(),t.roots.end(),a)==t.roots.end())t.roots.push_back(a);
            }
        }else if(in>>value){
            Ms n=number(value,864000000);
            if(token=="mate"){
                t.mate=true;
                if(value!="infinite"){t.limited=true;t.hard=std::max<Ms>(0,n-8);}
                return t;
            }
            if(token=="nodes"){t.nodes=std::max<Ms>(1,number(value,1LL<<55));t.analysis=true;}
            if(token=="depth"){t.depth=std::clamp<Ms>(n,1,90);t.analysis=true;}
            if(token=="movetime"){fixed=n;t.limited=true;}
            if(token=="byoyomi"){extra=n;t.limited=true;}
            if(token==(g.state.side?"wtime":"btime")){bank=n;t.limited=true;}
            if(token==(g.state.side?"winc":"binc")){inc=n;t.limited=true;}
        }
    }
    if(t.wait)t.limited=false;
    if(t.limited){
        if(fixed>=0)t.hard=t.target=std::max<Ms>(0,fixed-margin);
        else{
            Ms allowance=bank+extra;
            Ms reserve=std::min<Ms>(margin,allowance/2+3);
            Ms available=std::max<Ms>(0,allowance-reserve);
            int divisor=std::clamp(40-int(g.before.size()/5),18,40);
            Ms share=bank/divisor;
            Ms periodic=extra+inc;
            t.target=std::min(available,share+std::max(periodic/2,periodic-margin));
            t.hard=std::min(available,share*3+std::max(periodic/2,periodic-margin));
        }
    }
    return t;
}
/// 入力側だけが動かす時刻と停止信号。探索中に盤面や設定を変更しない。
struct Signals{
    std::atomic<Ms> startAt{0};
    std::atomic<bool> stop{false};
};
void think(Workspace& w,const Game& game,Task t,Signals& signal,Action book,bool reply){
    const auto& s=game.state;
    auto begin=tick();
    auto expired=[&](Ms budget){
        Ms zero=signal.startAt.load();
        return signal.stop.load()||(zero&&t.limited&&tick()-zero>=budget);
    };
    auto finish=[&](const std::string& out){
        while(!signal.stop&&(t.wait||!signal.startAt))std::this_thread::sleep_for(std::chrono::milliseconds(1));
        emit(out);
    };
    if(t.mate){
        Problem p{[&]{return expired(t.hard);}};
        Route route;
        auto r=solve(p,s,63,route);
        std::string answer="checkmate";
        if(r==Proof::yes)for(Action m:route)answer+=" "+notation(m);
        else answer+=r==Proof::no?" nomate":" timeout";
        finish(answer);return;
    }
    if(t.restricted&&t.roots.empty()){finish("bestmove resign");return;}
    if(!t.restricted&&win(s)){finish("bestmove win");return;}
    List legal;list(s,legal);
    if(!legal.size){finish("bestmove resign");return;}
    bool playNow=t.limited&&!t.analysis&&!t.restricted&&!t.ponder;
    if(playNow&&(book||legal.size==1)){
        finish("bestmove "+notation(book?book:legal.items[0]));return;
    }
    auto report=[&](const Decision& d,int64_t nodes){
        Ms elapsed=std::max<Ms>(tick()-begin,1);
        std::ostringstream row;
        row<<"info depth "<<d.depth<<" time "<<elapsed<<" nodes "<<nodes<<" nps "<<nodes*1000/elapsed<<" score ";
        if(abs(d.points)>30000)row<<"mate "<<(d.points>0?1:-1)*(victory-abs(d.points));
        else row<<"cp "<<d.points;
        row<<" pv";
        for(auto m:d.line){if(!m)break;row<<" "<<notation(m);}
        emit(row.str());
    };
    Decision d{};
    int64_t extra=0;
    if(playNow&&t.target>=20&&(s.pocket[s.side][Gold]||s.pocket[s.side][Rook]||
            s.pocket[s.side][Bishop]||count(occupied(s))<15||game.before.size()>=45)){
        Problem p{[&]{return expired(std::clamp<Ms>(t.target/19,1,32));}};
        Route line;
        if(solve(p,s,9,line)==Proof::yes){
            d.depth=int(line.size());d.points=victory-d.depth;
            std::copy(line.begin(),line.end(),d.line.begin());
            report(d,p.nodes);
        }
        extra=p.nodes;
    }
    if(!d.depth){
        w.expired=[&]{return expired(t.hard);};
        Action last=0;
        int stable=0,previous=0;
        w.notify=[&](const Decision& best){
            report(best,w.visited+extra);
            stable=last==best.line[0]?stable+1:0;
            bool danger=best.points<previous-120;
            previous=best.points;last=best.line[0];
            Ms soft=t.target;
            if(t.hard>soft){
                if(danger||!stable)soft=soft*3/2;
                else if(stable>=4)soft=soft*7/10;
            }
            return expired(std::min(t.hard,soft));
        };
        d=run(w,s,game.before,t.depth,t.nodes,t.roots);
        w.expired={};w.notify={};
    }
    std::string answer="bestmove "+notation(d.line[0]);
    if(reply&&d.line[1])answer+=" ponder "+notation(d.line[1]);
    finish(answer);
}
}
int main(){
    using namespace hibiki;
    setup();prepare();tune();
    auto book=opening();
    auto memory=std::make_unique<Workspace>();
    Game game{decode(start),{}};
    int hash=64,overhead=55;
    bool enabled=true,ponder=false,dirty=true;
    Signals signal;
    std::thread reader;
    auto stop=[&]{
        signal.stop=true;
        if(reader.joinable())reader.join();
    };
    auto allocate=[&]{
        if(dirty){clear(*memory,hash);dirty=false;}
    };
    for(std::string row;std::getline(std::cin,row);){
        std::istringstream in(row);
        std::string cmd,a,b;
        if(!(in>>cmd))continue;
        if(cmd=="usi"){
            emit("id name Hibiki 1.0\nid author Hibiki Project\n"
                 "option name UseBook type check default true\n"
                 "option name USI_Ponder type check default false\n"
                 "option name USI_Hash type spin default 64 min 1 max 1024\n"
                 "option name MoveOverhead type spin default 55 min 0 max 5000\nusiok");
        }else if(cmd=="isready"){
            if(!reader.joinable())allocate();
            emit("readyok");
        }else if(cmd=="ponderhit"){
            Ms zero=0;signal.startAt.compare_exchange_strong(zero,tick());
        }else if(cmd=="quit")break;
        else{
            stop();
            if(cmd=="setoption"&&in>>a>>cmd>>b>>a&&b=="value"){
                if(cmd=="USI_Ponder")ponder=a=="true";
                if(cmd=="UseBook")enabled=a=="true";
                if(cmd=="USI_Hash"){hash=std::max<Ms>(1,number(a,1024));dirty=true;}
                if(cmd=="MoveOverhead")overhead=number(a,5000);
            }else if(cmd=="usinewgame"){
                dirty=true;allocate();game={decode(start),{}};
            }else if(cmd=="position"){
                try{game=parse(in);}
                catch(const std::invalid_argument&){emit("info string invalid position");}
            }else if(cmd=="go"){
                Ms now=tick();
                Task t=request(in,game,overhead);
                signal.stop=false;signal.startAt=t.ponder?0:now;
                allocate();
                auto found=book.find(game.state.hash);
                Action pick=enabled&&found!=book.end()?found->second:0;
                reader=std::thread(think,std::ref(*memory),std::cref(game),t,std::ref(signal),pick,ponder);
            }
        }
    }
    stop();
}
