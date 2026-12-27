#include "clock.h"
#include <cassert>
#include <iostream>
using namespace hayate;
namespace {
void safety(){
    // why: 持ち時間が短くても設定した通信余裕を可能な限り確保して停止要求を送る。
    assert(allocate(140,-1,0,0,100,0).hard==40);
    assert(allocate(300,-1,0,0,60,0).hard==240);
    assert(allocate(1000,-1,0,0,100,0).hard==900);
    assert(allocate(0,0,0,0,0,0).hard==0);
    assert(allocate(-1,0,0,10000,60,0).hard==0);
    assert(allocate(-1,100,0,1000,60,0).hard<=40);
    assert(allocate(-1,0,500,0,100,0).hard==400);
    assert(allocate(-1,3,0,0,60,0).hard==0);
}
void combinations(){
    // why: 極端な組合せでもオーバーフローせず、次の加算額を先取りしない。
    for(int t:{0,1,5,20,100,300,1500,60000,1000000000})
        for(int byo:{0,500,1000000000})for(int inc:{0,1000,1000000000})
            for(int buffer:{0,30,100,5000}){
                auto x=allocate(-1,t,byo,inc,buffer,120);
                assert(0<=x.soft&&x.soft<=x.hard&&x.hard<=t+byo);
                if(t+byo>=2*buffer)assert(x.hard<=t+byo-buffer);
            }
}
}
int main(){
    // why: 対局時計の契約を、負荷で変動する実時間のテストと独立に保証する。
    safety();
    combinations();
    std::cout<<"持ち時間配分 OK\n";
}
