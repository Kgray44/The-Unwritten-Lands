#include "../../Source/UnwrittenLands/Kestrel/Assembly.h"
#include "../../Source/UnwrittenLands/Kestrel/Scenario.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
struct Summary{double Range=0,Height8=0,Sink8=0,MaxAlpha=0,StallSeconds=0,ZeroLiftSeconds=0,Duration=0,PeakLoad=0,PeakClimb=0,MinSink=0;};
static Summary Run(const Rig& r,Scenario s,bool recover,bool hold,int hz,int mode){
    Summary m;double last=0;
    const auto result=Fly(r,s,hz,60,[&](const FlightPoint& p){
        if(p.Seconds<=8){m.Height8=p.Position.z;m.Sink8=p.Velocity.z;}
        if(p.Seconds<8 && p.Open>.95){m.PeakLoad=std::max(m.PeakLoad,p.Aero.LoadFactor);m.PeakClimb=std::max(m.PeakClimb,p.Velocity.z);m.MinSink=std::min(m.MinSink,p.Velocity.z);m.MaxAlpha=std::max(m.MaxAlpha,std::abs(p.Aero.AlphaRad)*180/Pi);
            if(p.Aero.Stalled)m.StallSeconds+=p.Seconds-last;
            if(p.Aero.LiftN<1)m.ZeroLiftSeconds+=p.Seconds-last;}
        last=p.Seconds;
    },[&](Vec,double t,Vec w){if(mode==1){w.x+=3*Smooth01((t-2)/1.);w.z+=2*Smooth01((t-3)/.8)-3*Smooth01((t-5)/1.);}
        if(mode==2){w.y+=4*Smooth01((t-3)/1.);w.z-=2*Smooth01((t-5)/1.);}w.z*=1.-Smooth01((t-12)/3.);return w;},
        [&](double t,Vec,Vec,Controls c){c.Pitch=-.112;c.HoldPitch=hold;c.GroundCourseYaw=true;c.RecoverStall=recover;if(mode==2&&t>2&&t<5)c.Bank=.25;if(mode==3&&t<1.1)c.Bank=.707;if(mode==4&&t<2.2)c.Bank=.987;if(mode==5){c.Pitch=-.28;c.Bank=t<1.2?.48:0.;c.HoldPitch=t>1.2;}return c;});
    if(!result.Valid||!result.Landed)std::exit(2);
    m.Duration=result.Time;m.Range=std::hypot(result.Position.x,result.Position.y);
    return m;
}
int main(){
        // Historical assisted-controller qualification uses its original matched polar.
    auto assisted=Example(Archetype::Sparrow);assisted.Efficiency=.72;assisted.Curve=StockRig().Curve;assisted.Curve.Points[4]={.20,1.26,.058};assisted.Curve.Points[5]={.26,1.53,.084};assisted.Curve.Points[6]={.45,.86,.25};
    auto r=Derive(assisted).R;r.OpenSeconds=.45;
    auto prior=assisted;prior.Curve=StockRig().Curve;
    prior.Parts[0].SpanM=prior.Parts[1].SpanM=3.6;prior.Parts[2].SpanM=7.2;prior.Parts[2].AreaM2=11.5;prior.Parts[2].Kg=.34*11.5;
    auto oldRig=Derive(prior).R;oldRig.OpenSeconds=.45;
    const auto before=ComparePolar(oldRig,1.2),after=ComparePolar(r,1.2);
    std::printf("Sparrow stall speed old %.3f m/s new %.3f m/s; minimum sink %.3f -> %.3f; actual area %.1f -> %.1f\n",before.StallSpeedMs,after.StallSpeedMs,before.MinSinkMs,after.MinSinkMs,oldRig.AreaM2,r.AreaM2);
    if(!before.Valid||!after.Valid||after.StallSpeedMs>before.StallSpeedMs*.86||after.StallSpeedMs<6.5)return 1;
    Scenario live{60,{-.40,-5.31,-.77},{6.054,2.018,1.885},0,0,true};
    live.InitiallyLoaded=true;live.InitialWing={std::atan2(-5.31,-.40),4.5*Pi/180.,0};
    for(int hz:{60,120,240})for(int mode=0;mode<3;++mode){
        const auto old=Run(oldRig,live,false,true,hz,mode),now=Run(r,live,true,true,hz,mode);
        std::printf("%d mode%d hold old range %.2f time %.2f height8 %.2f sink8 %.2f maxalpha %.1f stall %.2f zero %.2f; new range %.2f time %.2f height8 %.2f sink8 %.2f maxalpha %.1f stall %.2f zero %.2f\n",hz,mode,old.Range,old.Duration,old.Height8,old.Sink8,old.MaxAlpha,old.StallSeconds,old.ZeroLiftSeconds,now.Range,now.Duration,now.Height8,now.Sink8,now.MaxAlpha,now.StallSeconds,now.ZeroLiftSeconds);
        if(old.ZeroLiftSeconds<3||old.MaxAlpha<90||old.Duration>8||now.ZeroLiftSeconds>.05||now.MaxAlpha>32||now.Height8<48||now.Duration<15||now.Range<100||now.StallSeconds>2.5)return 1;
    }
    // Second live incident: 30-degree bank and adverse wind after climbing.
    Scenario bank{60,{11.33,-7.08,2.07},{5.927,1.976,-1.151},0,0,true};
    bank.InitiallyLoaded=true;bank.InitialWing={std::atan2(-7.08,11.33),19.9*Pi/180.,30.4*Pi/180.};
    for(int hz:{60,120,240}){
        const auto old=Run(oldRig,bank,false,true,hz,3),now=Run(r,bank,true,true,hz,3);
        std::printf("turn %d Hz old maxalpha %.1f and sink8 %.2f time %.2f; repaired %.1f %.2f %.2f height8 %.2f stall %.2f\n",hz,old.MaxAlpha,old.Sink8,old.Duration,now.MaxAlpha,now.Sink8,now.Duration,now.Height8,now.StallSeconds);
        if(now.Height8<32||now.ZeroLiftSeconds>.1||now.MaxAlpha>42||now.Duration<old.Duration+8||now.Sink8< -4.)return 1;
    }
    // Third live incident: large ground speed, much lower actual airspeed
    // and 42.4-degree bank. Hold the turn briefly, then release it.
    Scenario fastBank{60,{15.05,-3.39,-.61},{6.512,2.171,.501},0,0,true};
    fastBank.InitiallyLoaded=true;fastBank.InitialWing={std::atan2(-3.39,15.05),-5.6*Pi/180.,42.4*Pi/180.};
    for(int hz:{60,120,240}){
        const auto old=Run(oldRig,fastBank,false,true,hz,4),now=Run(r,fastBank,true,true,hz,4);
        std::printf("tailwind bank %d Hz old alpha %.1f sink8 %.2f time %.2f; new %.1f %.2f %.2f height8 %.2f stall %.2f\n",hz,old.MaxAlpha,old.Sink8,old.Duration,now.MaxAlpha,now.Sink8,now.Duration,now.Height8,now.StallSeconds);
        if(now.ZeroLiftSeconds>.15||now.MaxAlpha>40||now.StallSeconds>2.5||now.Height8<32||now.Duration<12)return 1;
    }
    Scenario high{60,{-2.17,-13.57,-2.60},{6.523,2.174,1.662},0,0,true};
    high.InitiallyLoaded=true;high.InitialWing={std::atan2(-13.57,-2.17),-10.4*Pi/180.,0.};
    for(int hz:{60,120,240}){
        const auto old=Run(oldRig,high,false,true,hz,5),now=Run(r,high,true,true,hz,5);
        std::printf("high-energy bank %d Hz old %.2fg peak climb %.2f sink %.2f; new %.2fg climb %.2f sink %.2f height8 %.2f\n",hz,old.PeakLoad,old.PeakClimb,old.MinSink,now.PeakLoad,now.PeakClimb,now.MinSink,now.Height8);
        if(now.PeakLoad>1.6||now.PeakClimb>4.5||now.MinSink< -4.5||now.Height8<30||now.ZeroLiftSeconds>.2)return 1;
    }
    // Deliberate pull-up converts existing kinetic energy, never a thrust kick.
    for(int hz:{60,120,240}){
        Scenario dive{120,{16.19,-12.32,-19.69},{6.443,2.148,-.235},0,0,true};
        dive.InitiallyLoaded=true;const auto relative=dive.InitialVelocity-dive.Wind;dive.InitialWing={std::atan2(relative.y,relative.x),std::atan2(relative.z,std::hypot(relative.x,relative.y))+1.2*Pi/180.,0};
        double maxVZ=-1e9,peakLoad=0.,peakSpeed=0.,postSpeed=0.,beforeHeight=0.,afterHeight=0.,minHeight=120.,rise=0.;
        const auto pull=Fly(r,dive,hz,60,[&](const FlightPoint& p){
            if(p.Seconds<6){peakLoad=std::max(peakLoad,p.Aero.LoadFactor);peakSpeed=std::max(peakSpeed,p.Aero.SpeedMs);maxVZ=std::max(maxVZ,p.Velocity.z);minHeight=std::min(minHeight,p.Position.z);rise=std::max(rise,p.Position.z-minHeight);}
            if(p.Seconds<=.1)beforeHeight=p.Position.z;
            if(p.Seconds<=5){afterHeight=p.Position.z;postSpeed=p.Aero.SpeedMs;}
        },ConstantAir{},[](double t,Vec,Vec,Controls c){c.RecoverStall=true;c.GroundCourseYaw=true;c.Pitch=t<3.5?.28:0.;return c;});
        std::printf("swoop %d Hz peak climb %.2f peak load %.2fg rise %.2fm peak/5s speed %.2f/%.2f height %.2f->%.2f\n",hz,maxVZ,peakLoad,rise,peakSpeed,postSpeed,beforeHeight,afterHeight);
        if(!pull.Valid||!pull.Landed||maxVZ<.5||rise<1.||peakLoad>2.05||postSpeed>=peakSpeed)return 1;
    }
    // An ordinary non-stalled held angle remains unchanged.
    Attitude held{0,.05,-.2};Controls c;c.HoldPitch=true;c.RecoverStall=true;c.GroundCourseYaw=true;c.Bank=held.Bank/.75;
    const auto next=Control(r,held,{13,0,-.3},{},c,1./60.);
    if(std::abs(next.Pitch-held.Pitch)>1.e-10||std::abs(next.Bank-held.Bank)>1.e-10)return 1;
}
