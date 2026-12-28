#include "Kestrel/Variometer.h"
#include <cassert>
#include <iostream>
#include <limits>
#include <initializer_list>
using namespace Kestrel;
int main(){
    unsigned samples=0;
    for(int Hz:{60,120,240,0}){
        EnergyInstrument E;double T=0.,Speed=15.;
        assert(!E.Observe(T,false,-2.,Speed,120.,-2.,Gravity).Valid);
        for(int I=0;I<120;++I){
            const double Dt=Hz?1./Hz:I%2?1./240.:1./60.;
            Speed=std::sqrt(Speed*Speed+4.*Gravity*Dt);T+=Dt;
            auto R=E.Observe(T,true,-2.,Speed,120.-2.*T,-2.,Gravity);
            assert(R.Valid&&std::abs(R.EnergyMs)<1.e-8&&E.Direction==0);++samples;
        }
        assert(!E.Observe(T+.5,true,5.,9.,80.,.43,Gravity).Valid&&E.Direction==0);
        assert(E.Observe(T+.51,true,.43,9.,80.0043,.43,Gravity).Valid&&E.Direction==1);
        assert(!E.Observe(T+.52,false,-10.,25.,40.,-.44,Gravity).Valid&&E.Direction==0);
        assert(E.Observe(T+.53,true,-.44,25.,39.9956,-.44,Gravity).Valid&&E.Direction==-1);
        assert(!E.Observe(T+.53,true,0.,20.,39.9956,0.,Gravity).Valid&&E.Direction==0);
    }
    for(double Dt:{1./60.,1./120.,1./240.,.125}){
        EnergyInstrument E;const double G=9.8,V=-18.,Next=V-G*Dt,Z=180.+(V+Next)*(.5*Dt);
        E.Observe(0.,false,V,-V,180.,V,G);
        const auto B=E.Observe(Dt,true,Next,-Next,Z,Next,G);
        assert(B.Valid&&std::abs(B.EnergyMs)<1.e-8&&std::abs(B.ClimbMs-.5*(V+Next))<1.e-8&&E.Direction==0);
        assert(!E.Observe(2.*Dt,true,Next,-Next,Z+50.,Next,G).Valid&&E.Direction==0);
        assert(!E.Observe(3.*Dt,true,Next,-Next,Z+50.+Next*Dt,Next,Gravity).Valid);
        assert(!E.Observe(4.*Dt,true,Next,-Next,Z,Next,0.).Valid);
        assert(!E.Observe(5.*Dt,true,Next,-Next,Z,Next,G).Valid);
    }
    Variometer V;V.Prime(20.);
    const auto tiny=std::numeric_limits<double>::denorm_min();
    assert(!V.Step(.01,0.,20.,tiny).Valid);
    V.Prime(20.);assert(!V.Step(.01,0.,21.,std::numeric_limits<double>::max()).Valid);
    EnergyInstrument E;assert(!E.Observe(0.,false,0.,20.,120.,101.,Gravity).Valid);
    assert(!E.Observe(.01,true,0.,20.,120.,0.,Gravity).Valid);
    assert(!VarioCue(.249,60).Active&&!VarioCue(4.,0).Active&&!VarioCue(4.,101).Active);
    const auto up=VarioCue(2.,60),down=VarioCue(-2.,60);
    assert(up.Active&&down.Active&&up.Hz>down.Hz&&up.Gain>0.&&down.Gain>0.);
    assert(!VarioCue(std::numeric_limits<double>::quiet_NaN(),60).Active);
    std::cout<<"PASS "<<samples<<" paired energy-neutral dive samples, four ballistic intervals, climb/sink hysteresis, outage/correction/gravity/malformed refusal and mute\n";
}
