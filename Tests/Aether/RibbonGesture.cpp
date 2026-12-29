#include "Aether/RibbonGesture.h"
#include <cassert>
#include <iostream>
int main(){
    Aether::RibbonGesture key;
    using E=Aether::RibbonGesture::Event;
    assert(key.sample(0,false,true,true,false)==E::Cycle);
    for(int ms=1;ms<=1000;++ms){
        assert(key.sample(100,true,true,true,false)==E::Waiting);
        assert(key.sample(100+ms/2,true,true,true,false)==E::Waiting);
        assert(key.sample(100+ms,true,false,false,false)==(ms>=450?E::Choose:E::Cycle));
        assert(key.sample(2000,true,false,false,false)==E::Idle);
    }
    for(int cause=0;cause<4;++cause){
        assert(key.sample(100,true,true,true,false)==E::Waiting);
        if(!cause)key.reset();
        else assert(key.sample(cause==1?50:800,cause!=2,false,false,cause==3)==E::Blocked);
        assert(key.sample(900,true,false,false,false)==E::Idle);
    }
    std::cout<<"PASS 1000 Next releases and 4 context interruptions\n";
}
