#pragma once
#include "LivingField.h"
namespace Atmosphere {
// A measurement projection for Ingenuity/Navigation, independent of hardware
// ownership. SI, explicit validity and source identity. Bearings use +X = 0,
// +Y = 90 degrees, in the world's coordinates; map north conversion is separate.
struct InstrumentConfig {double ResponseSeconds=.3,MaxSpeedMs=40.,CalmMs=.05;};
struct InstrumentReading {
    bool Valid=false,BearingValid=false,Clipped=false;Identity SampleId{};double Seconds=0.;Vec PositionM{},RelativeWind{};
    double SpeedMs=0.,TowardDegrees=0.,FromDegrees=0.;
    std::optional<double> TemperatureC,PressurePa,Humidity;
};
class ApparentInstrument {
    bool ready=false;Identity previous{};double time=0.;Vec measured{};
public:
    InstrumentReading Observe(const Result& air,Vec mountVelocity,const InstrumentConfig& cfg,bool powered){
        if(!powered){ready=false;return {};}
        if(!air.Valid||!air.Id.World||!air.Id.TerrainRevision||!air.Id.WeatherRevision||!Between(air.Seconds,0.,1e9)||!air.Wind.Finite(60.)||!mountVelocity.Finite(200.)||
           !Between(cfg.ResponseSeconds,0.,60.)||!Between(cfg.MaxSpeedMs,.1,260.)||!Between(cfg.CalmMs,0.,1.))return {};
        const auto target=air.Wind-mountVelocity;
        const bool same=ready&&previous.World==air.Id.World&&previous.TerrainRevision==air.Id.TerrainRevision;
        if(same&&air.Seconds<time)return {};
        if(!same||cfg.ResponseSeconds==0.)measured=target;
        else measured=measured+(target-measured)*(1.-std::exp(-(air.Seconds-time)/cfg.ResponseSeconds));
        time=air.Seconds;previous=air.Id;ready=true;
        InstrumentReading out;out.Valid=true;out.SampleId=air.Id;out.Seconds=air.Seconds;out.PositionM=air.Position;out.RelativeWind=measured;
        out.SpeedMs=measured.Length();if(out.SpeedMs>cfg.MaxSpeedMs){out.RelativeWind=measured*(cfg.MaxSpeedMs/out.SpeedMs);out.SpeedMs=cfg.MaxSpeedMs;out.Clipped=true;}
        if(std::hypot(out.RelativeWind.x,out.RelativeWind.y)>cfg.CalmMs){
            out.BearingValid=true;out.TowardDegrees=std::fmod(std::atan2(out.RelativeWind.y,out.RelativeWind.x)*180./Kestrel::Pi+360.,360.);out.FromDegrees=std::fmod(out.TowardDegrees+180.,360.);
        }
        if(air.TemperatureAvailable&&Between(air.TemperatureC,-80.,60.))out.TemperatureC=air.TemperatureC;
        if(air.PressureAvailable&&Between(air.PressurePa,30000.,120000.))out.PressurePa=air.PressurePa;
        if(air.HumidityAvailable&&Between(air.RelativeHumidity,0.,1.))out.Humidity=air.RelativeHumidity;
        return out;
    }
};
}
