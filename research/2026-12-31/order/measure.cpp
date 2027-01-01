#include "engine.hpp"
using namespace sa;

int main(){
    initBoard();initValue();initEngine();
    auto engine=std::make_unique<Engine>();
    for(std::string line;std::getline(std::cin,line);){
        std::istringstream input(line);
        History past;
        auto b=load(flat);
        for(std::string token;input>>token;){
            auto m=lookup(b,token);
            if(!m)return 1;
            past.push_back(mark(b));
            b=moved(b,m);
        }
        reset(*engine,64);
        trace={};
        int64_t nodes=0;
        engine->completed=[&](const Analysis&){
            nodes=engine->nodes;
            return false;
        };
        auto a=think(*engine,b,past,88,160000);
        if(!a.depth||!a.pv[0])return 2;
        bool forcedMate=abs(a.score)>30000;
        int score=forcedMate?(a.score<0?-1:1)*(mate-abs(a.score)):a.score;
        std::cout<<"{\"result\":{\"move\":\""<<usi(a.pv[0])<<"\",\"depth\":"<<a.depth
                 <<",\"nodes\":"<<nodes<<",\"kind\":\""<<(forcedMate?"mate":"cp")
                 <<"\",\"score\":"<<score<<",\"pv\":[";
        for(int i=0;a.pv[i];i++)
            std::cout<<(i?",":"")<<"\""<<usi(a.pv[i])<<"\"";
        std::cout<<"]},\"spent\":"<<engine->nodes<<",\"rechecks\":"<<trace.rechecks
                 <<",\"raises\":"<<trace.raises<<",\"original\":[";
        for(size_t i=0;i<trace.original.size();i++){
            auto [m,value]=trace.original[i];
            std::cout<<(i?",":"")<<"[\""<<usi(m)<<"\","<<value<<"]";
        }
        std::cout<<"],\"moves\":[";
        for(size_t i=0;i<trace.moves.size();i++)
            std::cout<<(i?",":"")<<"\""<<usi(trace.moves[i])<<"\"";
        std::cout<<"]}\n";
    }
}
