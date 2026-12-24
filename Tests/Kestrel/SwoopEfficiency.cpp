#include "../../Source/UnwrittenLands/Kestrel/Assembly.h"
#include "../../Source/UnwrittenLands/Kestrel/Scenario.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
struct Result{double DiveSpeed=0,DiveHeight=0,Low=120,High=0,HighSpeed=0,Rise=0,PeakLoad=0,Ratio=0;};
Result Trial(const Rig& r,double pull,int hz){
    Scenario s{120,{14.,0,-1.},{},0,0,true};s.InitiallyLoaded=true;s.InitialWing={0,.04,0};
    Result result;bool raise=false;double started=0.,lowestSpeed=0.;
    const auto flight=Fly(r,s,hz,60,[&](const FlightPoint& p){
        if(p.Seconds<started||!raise){if(p.Aero.SpeedMs>result.DiveSpeed){result.DiveSpeed=p.Aero.SpeedMs;result.DiveHeight=p.Position.z;}}
        if(raise&&p.Seconds<started+6.){
            if(p.Position.z<result.Low){result.Low=p.Position.z;lowestSpeed=p.Aero.SpeedMs;}
            if(p.Position.z-result.Low>result.Rise){result.Rise=p.Position.z-result.Low;result.High=p.Position.z;result.HighSpeed=p.Aero.SpeedMs;}
            result.PeakLoad=std::max(result.PeakLoad,p.Aero.LoadFactor);
        }
    },ConstantAir{},[&](double t,Vec p,Vec v,Controls c){
        c.GroundCourseYaw=true;c.RecoverStall=true;
        if(!raise&&(v.Length()>=23.||p.z<80.||t>=5.)){raise=true;started=t;result.Low=p.z;lowestSpeed=v.Length();}
        c.Pitch=!raise?-.52:t<started+3.5?pull:0.;
        return c;
    });
    if(!flight.Valid||!flight.Landed)std::exit(2);
    const double lost=.5*(lowestSpeed*lowestSpeed-result.HighSpeed*result.HighSpeed);
    result.Ratio=lost>0.?Gravity*result.Rise/lost:0.;return result;
}
int main(){
    auto r=Derive(Example(Archetype::Sparrow)).R;
    double previous=0.;for(double height:{50.,200.,800.}){Scenario dive{height,{14.,0,0.},{},0,0,true};dive.InitiallyLoaded=true;double peak=0.;auto d=Fly(r,dive,120,60,[&](const FlightPoint& p){peak=std::max(peak,p.Aero.SpeedMs);},ConstantAir{},[](double,Vec,Vec,Controls c){c.Pitch=-.52;c.RecoverStall=true;c.GroundCourseYaw=true;return c;});std::printf("gravity dive %.0fm -> %.2fm/s airspeed\n",height,peak);if(!d.Valid||!d.Landed||peak<=previous+.2)return 1;previous=peak;}
    if(previous<40.)return 1;
    for(int hz:{60,120,240}){
        const auto gentle=Trial(r,.14,hz),strong=Trial(r,.28,hz);
        std::printf("%dHz moderate dive %.2fm/s then rise %.2fm retained %.2fm/s load %.2fg energy %.2f; full pull dive %.2fm/s rise %.2fm retained %.2fm/s load %.2fg energy %.2f\n",hz,gentle.DiveSpeed,gentle.Rise,gentle.HighSpeed,gentle.PeakLoad,gentle.Ratio,strong.DiveSpeed,strong.Rise,strong.HighSpeed,strong.PeakLoad,strong.Ratio);
        if(gentle.DiveSpeed<18||strong.DiveSpeed<18||gentle.Rise<.5||strong.Rise<1||gentle.HighSpeed<12.||strong.HighSpeed<4.||gentle.HighSpeed<strong.HighSpeed+2.||strong.Rise<gentle.Rise+1.||gentle.PeakLoad>2.1||strong.PeakLoad>2.1||gentle.Ratio<0||gentle.Ratio>1.001||strong.Ratio<0||strong.Ratio>1.001)return 1;
    }
}
