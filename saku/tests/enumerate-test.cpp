#include "board.hpp"
using namespace sa;
int main(){
    initBoard();
    Board b{};
    // why: 全候補と選択的な生成を別々に検査し、着手漏れを検出する。
    for(std::string token;std::cin>>token;){
        if(token=="startpos")b=load(flat);
        else{
            auto m=lookup(b,token);
            if(!m)return 1;
            b=moved(b,m);
        }
        Batch a,f;
        generate(b,a);generate(b,f,true);
        std::cout<<bool(check(b))<<" "<<declare(b)<<"|";
        for(int i=0;i<a.n;i++)if(check(moved(b,a.m[i])))std::cout<<usi(a.m[i])<<" ";
        for(auto batch:{&f,&a}){
            std::cout<<"|";
            for(int i=0;i<batch->n;i++)std::cout<<usi(batch->m[i])<<" ";
        }
        std::cout<<std::endl;
    }
}
