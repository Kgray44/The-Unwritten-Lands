#include "../../Source/UnwrittenLands/Kestrel/Inspection.h"
#include "../../Source/UnwrittenLands/Kestrel/Scenario.h"
#include "../../Source/UnwrittenLands/Kestrel/LivingAir.h"
#include "../../Source/UnwrittenLands/Atmosphere/LivingField.h"
#include "../../Source/UnwrittenLands/Kestrel/Variometer.h"
#include "../../Source/UnwrittenLands/Kestrel/FlightReadout.h"
#include "../../Source/UnwrittenLands/Kestrel/PracticeSurface.h"
#include <cstdlib>
#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
using namespace Kestrel;
static double Number(const char* s){
    std::size_t used=0;const std::string text=s;auto v=std::stod(text,&used);
    if(used!=text.size()||!std::isfinite(v))throw std::invalid_argument("invalid numeric value");
    return v;
}
int main(int argc,char** argv){
    if(argc!=18 && argc!=26 && argc!=30 && argc!=36 && argc!=52 && argc!=56 && argc!=58){std::cerr<<"FlightLab archetype(0..2) height speed vertical delay bank pitch windX windY mass area span thermal efficiency opening liftScale dragScale\n";return 2;}
    try{
        const auto choice=Number(argv[1]);if(choice<0||choice>2||std::floor(choice)!=choice)return 2;int k=static_cast<int>(choice);
        const auto Original=Example(static_cast<Archetype>(k));auto R=Derive(Original).R;
        Scenario S{Number(argv[2]),{Number(argv[3]),0,Number(argv[4])},{Number(argv[8]),Number(argv[9]),0},Number(argv[5]),Number(argv[6]),true};
        S.Pitch=Number(argv[7]);
        const auto mass=Number(argv[10]),area=Number(argv[11]),span=Number(argv[12]),thermal=Number(argv[13]);
        if(mass<0||area<0||span<0||thermal<0||thermal>8)return 2;
        if(mass>0)R.MassKg=mass;
        if(area>0)R.AreaM2=area;
        if(span>0)R.SpanM=span;
        const auto efficiency=Number(argv[14]),opening=Number(argv[15]),liftScale=Number(argv[16]),dragScale=Number(argv[17]);
        if(efficiency<0||opening<0||liftScale<.5||liftScale>1.5||dragScale<.5||dragScale>2)return 2;
        if(efficiency>0)R.Efficiency=efficiency;
        if(opening>0)R.OpenSeconds=opening;
        for(std::size_t i=0;i<R.Curve.Count;++i){R.Curve.Points[i].CL*=liftScale;R.Curve.Points[i].CD*=dragScale;}
        // Optional scheduled controls use the same in-game control law.
        double start=0,duration=0,bank=0,pitch=0,recovery=0,recoveryPitch=-.5,flareHeight=0,flarePitch=.5;
        if(argc>=26){
            start=Number(argv[18]);duration=Number(argv[19]);bank=Number(argv[20]);pitch=Number(argv[21]);
            recovery=Number(argv[22]);recoveryPitch=Number(argv[23]);flareHeight=Number(argv[24]);flarePitch=Number(argv[25]);
            if(start<0||start>600||duration<0||duration>120||std::abs(bank)>1||std::abs(pitch)>1||
               recovery<0||recovery>120||std::abs(recoveryPitch)>1||flareHeight<0||flareHeight>30||std::abs(flarePitch)>1)return 2;
        }
        double ridgeX=0,ridgeY=0,exposure=1;
        if(argc>=30){S.Density=Number(argv[26]);ridgeX=Number(argv[27]);ridgeY=Number(argv[28]);exposure=Number(argv[29]);
            if(S.Density<.3||S.Density>1.6||std::abs(ridgeX)>2||std::abs(ridgeY)>2||exposure<0||exposure>1)return 2;}
        std::array<PartObservation,6> Observations{};
        for(std::size_t I=0;I<Observations.size();++I){
            auto Condition=argc>=36?Number(argv[30+I]):1.;
            if(Condition<0||Condition>1)return 2;
            Observations[I]={Original.Parts[I].Id,1000+I,Condition,true};
        }
        double mode=0,tx=150,ty=0,tr=80,th=300,tl=600,ta=0,td=1,heat=1,shade=0,ch=18,gust=0,cloud=0,wet=0,sun=90,seed=31;
        if(argc>=52){mode=Number(argv[36]);tx=Number(argv[37]);ty=Number(argv[38]);tr=Number(argv[39]);th=Number(argv[40]);tl=Number(argv[41]);ta=Number(argv[42]);td=Number(argv[43]);heat=Number(argv[44]);shade=Number(argv[45]);ch=Number(argv[46]);gust=Number(argv[47]);cloud=Number(argv[48]);wet=Number(argv[49]);sun=Number(argv[50]);seed=Number(argv[51]);}
        const auto in=Atmosphere::Between;
        if(!(mode==0||mode==1)||!in(tx,-500,500)||!in(ty,-500,500)||!in(tr,5,300)||!in(th,20,1500)||!in(tl,10,3600)||!in(ta,0,3600)||!in(td,0,1)||!in(heat,0,1)||!in(shade,0,1)||!in(ch,1,100)||!in(gust,0,1)||!in(cloud,0,1)||!in(wet,0,1)||!in(sun,-18,90)||!in(seed,0,1000000)||std::floor(seed)!=seed)return 2;
        double sourceShade=shade,sourceRain=0.,solarYaw=0.,useAspect=0.;
        if(argc>=56){sourceShade=Number(argv[52]);sourceRain=Number(argv[53]);solarYaw=Number(argv[54]);useAspect=Number(argv[55]);}
        if(!in(sourceShade,0,1)||!in(sourceRain,0,1)||!in(solarYaw,-180,180)||!(useAspect==0||useAspect==1))return 2;
        double envelope=0.,holdRelease=0.;if(argc>=58){envelope=Number(argv[56]);holdRelease=Number(argv[57]);if(!(envelope==0||envelope==1)||!(holdRelease==0||holdRelease==1))return 2;}
        const double elevation=Pi*sun/180.,yaw=Pi*solarYaw/180.;
        const Vec towardSun{-std::cos(elevation)*std::cos(yaw),-std::cos(elevation)*std::sin(yaw),std::sin(elevation)};
        const double sourceFactor=(1.-.8*sourceShade)*(1.-sourceRain)*(useAspect?Atmosphere::SourceInsolation(towardSun,std::clamp(ridgeX,-1.25,1.25),std::clamp(ridgeY,-1.25,1.25)):1.);
        const double effectiveHeat=heat*Atmosphere::HeatFactor(sun,cloud,wet,0.,0.);
        Atmosphere::Result latestAir;Variometer vario;PracticeSurface surface;NaturalBank bankResponse;
        std::vector<std::array<double,10>> airTrace;airTrace.reserve(6001);std::vector<std::array<double,4>> stallTrace;stallTrace.reserve(6001);
        auto polar=ComparePolar(R,S.Density);if(!polar.Valid)return 2;
        std::vector<FlightPoint> points;points.reserve(6001);std::uint64_t counter=0;double last=0,stallSeconds=0,firstStall=-1,maxSpeed=0,peakForceN=0;bool stalled=false;unsigned stallEvents=0;
        const auto result=Fly(R,S,120,60,[&](const FlightPoint& p){
            const bool now=p.Open>.9&&p.Aero.Stalled;
            if(now){stallSeconds+=p.Seconds-last;if(!stalled){++stallEvents;if(firstStall<0)firstStall=last;}}
            stalled=now;last=p.Seconds;maxSpeed=std::max(maxSpeed,p.Aero.SpeedMs);peakForceN=std::max(peakForceN,p.Aero.Total.Length());
            const auto vr=vario.Step(1./120.,p.Velocity.z,p.Aero.SpeedMs);
            if(++counter%12==0||p.Position.z==0){points.push_back(p);airTrace.push_back({p.Seconds,latestAir.Wind.x,latestAir.Wind.y,latestAir.Wind.z,latestAir.RidgeMs,latestAir.ThermalMs,latestAir.WakeMs,latestAir.Exposure,p.Velocity.Length(),vr.Valid?vr.EnergyMs:0.});const auto margin=StallMargin(R,p.Aero.SpeedMs,S.Density,p.Wing.Bank,p.Aero.AlphaRad,p.Open>.9&&p.Aero.Stalled);stallTrace.push_back({p.Seconds,margin.LimitMs,margin.Risk,margin.Ratio});}
        },
            [&](Vec p,double t,Vec wind){
                if(mode==1){
                    Atmosphere::Query q;q.Id={1,1,1};q.Seed=static_cast<std::uint64_t>(seed);q.Seconds=t+ta;q.Horizontal=wind;q.Prevailing=wind*td;q.Position=p;
                    q.Gust=gust;q.Heat=effectiveHeat;q.CanopyKnown=true;q.CanopyShade=shade;q.CanopyHeightM=ch;
                    const auto terrain=[&](double x,double y)->std::optional<double>{return 10.+ridgeX*x+ridgeY*y;};
                    latestAir=Atmosphere::Sample(q,terrain,[&](double,double){return sourceFactor;});if(latestAir.Valid)return latestAir.Wind;
                }else{
                    AirFacts a{1,1,t+ta,wind*(1.+.12*gust),exposure,ridgeX,ridgeY,0,effectiveHeat*sourceFactor};
                    const Thermal source{1,{tx,ty,0},wind*td,0,tl,tr,th,thermal};
                    const auto sample=SampleAir(a,p,true,thermal>0?std::span<const Thermal>{&source,1}:std::span<const Thermal>{});
                    latestAir={};latestAir.Valid=sample.Valid;latestAir.Wind=sample.Valid?sample.Wind:wind;latestAir.RidgeMs=sample.RidgeMs;latestAir.ThermalMs=sample.ThermalMs;latestAir.Exposure=exposure;
                    return latestAir.Wind;
                }
                latestAir={};latestAir.Wind=wind;return wind;
            },[&](double t,Vec p,Vec v,Controls c){
                if(duration>0&&t>=start&&t<start+duration){c.Pitch=pitch;c.Bank=bank;}
                else if(duration>0&&recovery>0&&t>=start+duration&&t<start+duration+recovery){c.Pitch=recoveryPitch;c.Bank=0;}
                if(flareHeight>0&&p.z<=flareHeight&&v.z<0){c.Pitch=flarePitch;c.Bank=0;}
                if(envelope==1.){const bool loaded=t>=S.DeployAtSeconds+R.OpenSeconds;const bool held=holdRelease==1.&&duration>0&&t>=start+duration+recovery;const double airspeed=(v-latestAir.Wind).Length();c.Bank=bankResponse.Step(c.Bank,1./120.,65);c.Pitch=surface.Step(c.Pitch,p.z,airspeed,v.z,1./120.,loaded,&R,S.Density,c.Bank,65,held);c.FlapDrag=surface.ExtraDrag();c.ApproachFlare=surface.Flaring;c.RecoverStall=true;c.GroundCourseYaw=true;c.HoldPitch=held;c.YawFollow=LaunchYawFollow(t-S.DeployAtSeconds);}
                return c;
            });
        if(!result.Valid)return 3;
        std::cout<<std::setprecision(10)<<"{\"mass\":"<<R.MassKg<<",\"area\":"<<R.AreaM2<<",\"span\":"<<R.SpanM
          <<",\"density\":"<<S.Density<<",\"time\":"<<result.Time<<",\"landed\":"<<(result.Landed?"true":"false")
          <<",\"range\":"<<std::hypot(result.Position.x,result.Position.y)<<",\"x\":"<<result.Position.x<<",\"y\":"<<result.Position.y
          <<",\"loaded\":"<<result.LoadedSeconds<<",\"energyResidual\":"<<result.MaxEnergyResidualJ
          <<",\"stallSeconds\":"<<stallSeconds<<",\"stallEvents\":"<<stallEvents<<",\"firstStallSeconds\":"<<firstStall
          <<",\"maxLoad\":"<<result.MaxLoad<<",\"peakAirspeed\":"<<maxSpeed<<",\"landingVerticalMs\":"<<(result.Landed?result.Velocity.z:0)
          <<",\"bestRatio\":"<<polar.BestRatio<<",\"bestSpeed\":"<<polar.BestSpeedMs<<",\"minSink\":"<<polar.MinSinkMs
          <<",\"stallSpeed\":"<<polar.StallSpeedMs<<",\"polar\":[";
        bool polarFirst=true;
        for(int i=0;i<=120;++i){
            const auto q=PolarAt(R,S.Density,-.05+(R.Curve.StallRad+.05)*i/120.);
            if(!q.Valid)continue;
            if(!polarFirst)std::cout<<',';
            polarFirst=false;
            std::cout<<'['<<q.SpeedMs<<','<<q.SinkMs<<','<<q.Ratio<<','<<q.AlphaRad*180/Pi<<','<<q.CL<<','<<q.CD<<']';
        }
        std::cout<<"],\"inspection\":{";
        const bool Comparable=area==0&&span==0&&peakForceN>0;
        const auto Inspection=Comparable?InspectRig(Original,Observations,peakForceN,true):RigInspection{};
        std::cout<<"\"comparable\":"<<(Comparable?"true":"false")<<",\"peakForceN\":"<<peakForceN
                 <<",\"status\":"<<static_cast<unsigned>(Inspection.Status)<<",\"parts\":[";
        bool partFirst=true;
        if(Comparable)for(const auto& Part:Inspection.Parts){
            if(!partFirst)std::cout<<',';
            partFirst=false;
            std::cout<<'['<<static_cast<unsigned>(Part.Role)<<','<<Part.Condition<<','<<Part.ForceMargin<<','<<Part.BendMargin<<']';
        }
        std::cout<<"]},\"trace\":[";
        bool first=true;
        for(const auto& p:points){
            if(!first)std::cout<<',';
            first=false;
            std::cout<<'['<<p.Seconds<<','<<p.Position.x<<','<<p.Position.y<<','<<p.Position.z<<','<<p.Aero.SpeedMs<<','<<p.Velocity.z
              <<','<<p.Aero.LiftN<<','<<p.Aero.DragN<<','<<p.Aero.AlphaRad*180/Pi<<','<<p.Wing.Bank*180/Pi
              <<','<<p.Aero.LoadFactor<<','<<p.EnergyJ<<','<<p.Open<<','<<p.AirWorkJ<<','<<p.Wing.Pitch*180/Pi<<','<<(p.Open>.9&&p.Aero.Stalled?1:0)<<']';
        }
        std::cout<<"],\"airTrace\":[";first=true;
        for(const auto& p:airTrace){if(!first)std::cout<<',';first=false;std::cout<<'[';for(std::size_t i=0;i<p.size();++i){if(i)std::cout<<',';std::cout<<p[i];}std::cout<<']';}
        std::cout<<"],\"stallTrace\":[";first=true;for(const auto& p:stallTrace){if(!first)std::cout<<',';first=false;std::cout<<'['<<p[0]<<','<<p[1]<<','<<p[2]<<','<<p[3]<<']';}std::cout<<"]}\n";
    }catch(const std::exception&){std::cerr<<"Invalid parameters\n";return 2;}
}
