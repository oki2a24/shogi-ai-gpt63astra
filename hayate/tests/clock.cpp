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
void suddenDeath(){
    // why: 時間を補充できない対局では、毎回上限まで読み通信に4ms掛かっても長手数に耐えたい。
    for(int initial:{1200,5000}){
        int remaining=initial;
        for(int ply=0;ply<256;ply+=2){
            auto x=allocate(-1,remaining,0,0,100,ply);
            assert(0<=x.soft && x.soft<=x.hard);
            remaining-=int(x.hard)+4;
            assert(remaining>0);
        }
    }
    // why: 切れ負け用の余裕を固定時間・秒読み・加算から二重に差し引かない。
    assert(allocate(300,5000,0,0,100,150).hard==200);
    assert(allocate(-1,5000,200,0,100,150).soft==5000/18+200);
    assert(allocate(-1,5000,0,100,100,150).soft==5000/18+90);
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
    suddenDeath();
    combinations();
    std::cout<<"持ち時間配分 OK\n";
}
