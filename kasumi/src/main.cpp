#include "search.hpp"
#include <thread>
#include <mutex>
#include <map>
#include <limits>
using namespace std;
atomic<bool> waiting{false};
thread worker;
int hashMB=64,margin=50,allocation=0;
bool book=true,sendPonder=false;
Board current=parse(start);
mutex output;
void sendLine(string line){
    lock_guard<mutex> lock(output);
    cout<<line<<endl;
}
vector<int> variation(int m,int depth){
    vector<int> pv;
    Board p=current;
    for(int i=0;i<depth&&m;i++){
        if(i&&findMove(p,usi(m))!=m)break;
        pv.push_back(m);
        p=play(p,m);
        const auto& slot=table[p.key%table.size()];
        m=slot.key==p.key?slot.move:0;
    }
    return pv;
}
vector<Record> history;
string sequence;
void finish(){
    stopped=true;waiting=false;
    if(worker.joinable())worker.join();
}
void position(istringstream& in){
    string w,fen,line;
    in>>w;
    if(w=="sfen"){
        for(int i=0;i<4;i++){if(!(in>>w))throw 1;fen+=w+" ";}
    }else if(w=="startpos")fen=start;
    else throw 1;
    Board p=parse(fen);
    vector<Record> h;
    if(in>>w){
        if(w!="moves")throw 1;
        while(in>>w){
            int m=findMove(p,w);
            if(!m)throw 1;
            h.push_back({p.key,check(p)});
            p=play(p,m);
            line+=w+" ";
        }
    }
    current=p;history=h;sequence=fen==start?line:"-";
}
// 攻方は一つ、玉方はすべての応手を証明する。深さ切れは未確定。
int prove(const Board& p,int left,bool attack,vector<int>& pv){
    if(expired())throw 0;
    nodes++;
    bool unknown=false,any=false;
    for(int m:legal(p)){
        Board q=play(p,m);
        if(attack&&!check(q))continue;
        any=true;
        if(!left)return 0;
        vector<int> line;
        int v=prove(q,left-1,!attack,line);
        if(!v)unknown=true;
        if(attack&&v>0){
            pv={m};pv.insert(pv.end(),line.begin(),line.end());return 1;
        }
        if(!attack&&v<0)return -1;
        if(!attack&&line.size()+1>pv.size()){
            pv={m};pv.insert(pv.end(),line.begin(),line.end());
        }
    }
    if(!any)return attack?-1:1;
    return unknown?0:attack?-1:1;
}
string mateAnswer(){
    nodes=0;limit=numeric_limits<long long>::max();
    try{
        for(int d=1;d<80;d+=2){
            vector<int> pv;
            int v=prove(current,d,true,pv);
            if(v<0)return "checkmate nomate";
            if(v>0){
                string out="checkmate";
                for(int m:pv)out+=" "+usi(m);
                return out;
            }
        }
    }catch(int){}
    return "checkmate timeout";
}
int number(string s){
    size_t pos;
    int n=stoi(s,&pos);
    if(pos!=s.size()||n<0||n>1000000000)throw 1;
    return n;
}
void go(istringstream& in){
    map<string,int> opt;
    string w;
    bool ponder=false,infinite=false,tsume=false;
    allowed.clear();
    while(in>>w){
        if(w=="ponder")ponder=true;
        else if(w=="infinite")infinite=true;
        else if(w=="searchmoves"){
            while(in>>w){
                int m=findMove(current,w);
                if(m)allowed.push_back(m);
            }
        }else{
            string value;
            if(!(in>>value))throw 1;
            if(w=="mate"){
                tsume=true;
                if(value=="infinite"){infinite=true;continue;}
            }
            opt[w]=number(value);
        }
    }
    bool black=current.s>0;
    int remain=opt[black?"btime":"wtime"],inc=opt[black?"binc":"winc"];
    int divisor=history.size()<25?42:history.size()<85?30:20;
    int ms=opt.count("movetime")?opt["movetime"]:min(remain,remain/divisor+inc)+opt["byoyomi"];
    if(tsume)ms=opt["mate"];
    int depth=opt.count("depth")?clamp(opt["depth"],1,80):80;
    long long budget=opt.count("nodes")?max(1,opt["nodes"]):numeric_limits<long long>::max();
    bool fixed=!ms&&(opt.count("depth")||opt.count("nodes"));
    allocation=max(1,ms-margin);
    long long begin=nowMs();
    deadline=ponder||infinite||fixed?0:begin+allocation;
    stopped=false;waiting=ponder||(!tsume&&infinite);
    worker=thread([=]{
        string out;
        static const map<string,string> opening={
            {"","2g2f"},{"7g7f ","8c8d"},{"2g2f ","8c8d"},
            {"2g2f 8c8d ","2f2e"},{"2g2f 3c3d ","7g7f"},
            {"2g2f 8c8d 2f2e ","8d8e"},{"7g7f 8c8d 2g2f ","8d8e"}};
        if(tsume)out=mateAnswer();
        else if(declare(current))out="bestmove win";
        else if(!fixed&&!infinite&&!ponder&&allowed.empty()&&legal(current).size()==1)
            out="bestmove "+usi(legal(current).front());
        else if(book&&!fixed&&!infinite&&!ponder&&allowed.empty()&&opening.count(sequence)
            &&findMove(current,opening.at(sequence)))out="bestmove "+opening.at(sequence);
        else{
            int predicted=0;
            report=[begin,&predicted]{
                long long elapsed=max(1LL,nowMs()-begin);
                ostringstream line;
                line<<"info depth "<<completed<<" time "<<elapsed<<" nodes "<<nodes
                    <<" nps "<<nodes*1000/elapsed<<" score ";
                if(abs(lastScore)>28000)line<<"mate "<<(lastScore>0?mate-lastScore:-mate-lastScore);
                else line<<"cp "<<lastScore;
                line<<" pv";
                auto pv=variation(best,completed);
                predicted=pv.size()>1?pv[1]:0;
                for(int move:pv)line<<" "<<usi(move);
                sendLine(line.str());
            };
            int m=solve(current,history,depth,budget);
            report=nullptr;
            out=m?"bestmove "+usi(m):"bestmove resign";
            if(sendPonder&&predicted)out+=" ponder "+usi(predicted);
        }
        while(waiting&&!stopped)this_thread::sleep_for(chrono::milliseconds(1));
        sendLine(out);
    });
}
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    reset(hashMB);
    string line;
    while(getline(cin,line)){
        istringstream in(line);
        string cmd,w,name,v;
        in>>cmd;
        try{
            if(cmd=="quit")break;
            if(cmd=="isready"){sendLine("readyok");continue;}
            if(cmd=="ponderhit"){deadline=nowMs()+allocation;waiting=false;continue;}
            finish();
            if(cmd=="usi")cout<<"id name Kasumi 1.0\nid author Kasumi Project\n"
                "option name USI_Hash type spin default 64 min 1 max 512\n"
                "option name USI_Ponder type check default false\n"
                "option name MoveOverhead type spin default 50 min 0 max 5000\n"
                "option name UseBook type check default true\nusiok"<<endl;
            else if(cmd=="setoption"&&in>>w>>name>>w>>v){
                if(name=="USI_Hash"){hashMB=clamp(number(v),1,512);reset(hashMB);}
                if(name=="MoveOverhead")margin=min(number(v),5000);
                if(name=="UseBook")book=v=="true";
                if(name=="USI_Ponder")sendPonder=v=="true";
            }
            else if(cmd=="usinewgame")reset(hashMB);
            else if(cmd=="position")position(in);
            else if(cmd=="go")go(in);
            else if(cmd=="legal"){
                cout<<"legal";
                for(int m:legal(current))cout<<" "<<usi(m);
                cout<<endl;
            }
        }catch(...){cout<<"info string invalid input"<<endl;}
    }
    finish();
}
