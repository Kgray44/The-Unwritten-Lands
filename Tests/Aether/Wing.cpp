#include "Aether/FirstLight.h"
#include "Kestrel/MovementBoundary.h"
#include <cassert>
#include <iostream>

// Matched bench passes. Integrate gravity once outside the flight owner.
// No terrain, collision, landing, input device or Unreal movement evidence.
static double pass(double offset){
    Aether::Session s;
    for(auto c:{"awakening","prepared","equip","updraft","stow","advance 9"})
        assert(s.submit(s.log.size()+1,c).ok);
    Kestrel::MovementState state{Kestrel::Equipped(1,2,3)};
    state.Equipment.Mode=Kestrel::Phase::Loaded;state.Equipment.Open=1;
    Kestrel::Vec v{14,0,-1},p{-12,offset,20};
    constexpr double dt=.01;
    for(unsigned i=0;i<300;i++){
        if(i&&i%100==0)assert(s.submit(s.log.size()+1,"advance 1").ok);
        auto a=s.air.sample({1,1,9+i*dt,{},1,0,0,0,1},p,true,(i%100)*dt);
        assert(a.Valid);
        Kestrel::FrameInput f{1,2,3,i+1,7,i*dt,dt,v*100,a.Wind,1.2,
            {true,true,true,true,true,false},{i>210?-.5:0.,i>110?.35:0.,1}};
        auto step=Kestrel::ProposeMovement(Kestrel::StockRig(),state,f);
        assert(step.Valid);
        state=step.Next;
        v=v+(step.AccelerationCmS2*.01-Kestrel::Vec{0,0,9.81})*dt;
        p=p+v*dt;
        if(i%100==0)std::cout<<"offset "<<offset<<" m, t "<<i*dt<<" s: vertical "<<a.Wind.z
            <<" m/s airspeed "<<step.Forces.SpeedMs<<" m/s bank "<<state.Wing.Bank<<" rad z "<<p.z
            <<" m, reserve "<<s.air.left*s.air.power()<<" J\n";
    }
    assert(s.stock.core.joules==400&&state.Wing.Bank!=0);
    return p.z;
}
int main(){
    auto inside=pass(0),outside=pass(60);
    assert(std::abs(inside-outside)>.001);
    std::cout<<"PASS portable final heights "<<inside<<" / "<<outside<<" m\n";
}
