#include "search.hpp"
#include <algorithm>
#include <atomic>
#include <iostream>
#include <random>
#include <sstream>
#include <thread>

using namespace dawn;

namespace {
std::string game(Search &engine,int id,int budget) {
    engine.reset();
    std::mt19937 rng(id+170311);
    Board b=read(Start);
    Path path={{b.key,false}};
    int outcome=0,randomEnd=8+rng()%9;
    std::ostringstream data;
    for (int i=0;i<240;i++) {
        int sign=b.turn?-1:1;
        Repeat r=repetition(path);
        if (r!=Repeat::None) {
            outcome=sign*(r==Repeat::Loss?-1:r==Repeat::Win?1:0);
            break;
        }
        if (declaration(b)) {outcome=sign; break;}
        Limits l;
        l.nodes=budget;
        if (i<randomEnd&&!b.check) {
            l.nodes=std::min(800,budget);
            if (rng()%100<62) {
                List all;
                generate(b,all);
                std::shuffle(all.moves,all.moves+all.size,rng);
                l.restricted=true;
                int count=std::min(all.size,3+int(rng()%10));
                l.candidates.assign(all.moves,all.moves+count);
            }
        }
        auto result=engine.run(b,path,l);
        if (result.pv.empty()) {outcome=-sign; break;}
        if (std::abs(result.score)>=4200) {outcome=result.score>0?sign:-sign; break;}
        Move m=result.pv.front();
        // 30000 は学習対象外。先手視点の探索値は手番の反転時に符号を変える。
        int label=i<randomEnd||!result.depth?30000:sign*result.score;
        data<<" "<<notation(m)<<","<<label;
        b=play(b,m);
        path.push_back({b.key,bool(b.check)});
    }
    return std::to_string(id)+" "+std::to_string(outcome)+data.str();
}
}

/// 対局単位の固定シードで、処理順と独立に棋譜と探索値を出力する。
int main(int argc,char **argv) {
    if (argc!=5) return 1;
    int start=std::stoi(argv[1]),count=std::stoi(argv[2]);
    int nodes=std::stoi(argv[3]),jobs=std::stoi(argv[4]);
    if (start<0||start>100000000||count<1||count>100000||nodes<1||jobs<1||jobs>64) return 1;
    std::vector<std::string> rows(count);
    std::atomic<int> next{},done{};
    std::vector<std::thread> threads;
    for (int j=0;j<jobs;j++) threads.emplace_back([&] {
        Search search(4);
        for (;;) {
            int i=next++;
            if (i>=count) break;
            rows[i]=game(search,start+i,nodes);
            int finished=++done;
            if (finished%200==0) std::cerr<<finished<<" 局完了\n";
        }
    });
    for (auto &t:threads) t.join();
    for (auto &row:rows) std::cout<<row<<"\n";
    return !std::cout;
}
