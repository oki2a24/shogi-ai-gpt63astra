#include "score.h"
#include <cassert>
using namespace hibiki;
int main(){
    setup();prepare();
    // why: 同じ金銀2枚でも、守り合う陣形と離れた形は区別したい。
    auto feature=[](const char* position){
        Sample x;score(decode(position),&x);
        for(int id:x.terms)if(id>=15100&&id<15200)return id;
        return 0;
    };
    int connected=feature("4k4/9/9/9/9/9/9/3GS4/4K4 b - 1");
    int separate=feature("4k4/9/9/9/9/9/9/3G1S3/4K4 b - 1");
    assert(connected&&separate&&connected!=separate);
}
