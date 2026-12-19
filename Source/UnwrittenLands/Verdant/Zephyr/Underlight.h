#pragma once
#include "Drift.h"

namespace Verdant::Zephyr
{
// Weather and site are borrowed only at emission. No separate rain history,
// time of day or ecological placement map. Wetness outlasts a passing shower.
struct Patch
{
    double Shade{},Sun{},Meadow{},Moisture{},Temperature{},Exposure{},Bedrock{},WaterDistance{};
};

inline std::optional<Kind> Activity(const Patch& site,Breeze air,bool daylight,bool water,double draw)
{
    const double wind2=air.Wind.Squared();
    if (air.Rain>.08 || site.Temperature<5.) return {};
    const bool humid=site.Moisture>.63 || site.WaterDistance<2.5 || water;
    if (humid && site.Temperature>9. && wind2<18. && draw<.56)
        return Kind::Gnat;
    if (water || !daylight || air.Wet>.36) return {};
    if (site.Bedrock>.36 && site.Exposure>.56 && wind2>49. && air.Gust>.55)
        return Kind::Grit;
    if (site.Sun<.35 || wind2<.25 || wind2>144.) return {};
    if (site.Meadow>.24 && site.Shade<.44)
        return draw>.48 ? Kind::Tuft : Kind::Pollen;
    if (site.Shade>.18 && site.Shade<.69 && site.Moisture<.59 && draw<.35)
        return Kind::Dust;
    return {};
}

// At most one nearby environmental probe per emission opportunity.
// Camera defines the budget area only, never an attachment or a moving origin.
template<class Contact>
inline Flake Nearby(const Terra::Valley::World& world,const Biosphere::Woodland::Canopy& stand,
                    V eye,Breeze air,bool daylight,unsigned key,Contact&& sample,unsigned& queries)
{
    const double bearing=Tau*Draw(key,15),radius=.8+4.4*Draw(key,16);
    const double x=eye.X+radius*std::cos(bearing),y=eye.Y+radius*std::sin(bearing);
    const auto site=world.At(x,y);
    if (!site || !Biosphere::Woodland::Usable(*site) || std::abs(site->ElevationM-eye.Z)>6.) return {};
    const auto cover=stand.At(world,x,y);
    if (!cover) return {};
    const auto plants=Wildwood::Habitat(world.Field,x,y,site->ElevationM,std::tan(site->SlopeRad),site->Moisture);
    const Patch patch{cover->Shade,cover->Sun,plants.Meadow,site->Moisture,site->TemperatureC,
                      site->Exposure,site->Bedrock,site->WaterM};
    ++queries;
    const auto hit=sample(V{x,y,site->ElevationM});
    if (!hit) return {};
    const auto kind=Activity(patch,air,daylight,hit->Water,Draw(key,17));
    if (!kind) return {};
    Flake f;
    f.Type=*kind;
    f.Tint=Draw(key,18);
    f.Angle=Tau*Draw(key,19);
    f.PhaseRad=Tau*Draw(key,20);
    f.Life=f.Type==Kind::Grit ? 1.8 : 3.+3.*f.Tint;
    f.Length=f.Type==Kind::Tuft ? .018 : f.Type==Kind::Gnat ? .005 : .0035;
    const double height=f.Type==Kind::Grit ? .11 : .45+1.1*Draw(key,21);
    f.P={x,y,hit->Height+height};
    return f;
}

inline void Drip(Flake& f)
{
    f.Type=Kind::Drop;
    f.Length=.006+.005*f.Tint;
    f.Life=2.4;
}

// Shares all rendering, contact and liveness slots with the canopy.
struct Underlight
{
    double Delay{};
    unsigned Sequence{};

    template<class Contact,class Light>
    Frame Advance(Pool& pool,const Terra::Valley::World& world,const Biosphere::Woodland::Canopy& stand,
                  V eye,Breeze air,double delta,Contact&& sample,Light&& daylight)
    {
        Frame result;
        if (!(delta>0.) || !std::isfinite(delta)) return result;
        Delay-=std::min(delta,1./15.);
        if (Delay>0.) return result;
        const unsigned key=Coast::Scramble(world.Digest^0xb9edbb49u^(++Sequence*0x639b653du));
        Delay=.38+.79*Draw(key,11);
        const double water=std::max(air.Rain,air.Wet);
        if (water>.09 && Draw(key,12)<std::min(.92,water*(.85+.56*air.Gust)))
        {
            if (const auto parent=Select(stand,eye,key,result.Reads))
            {
                auto f=Shed(*parent,key);
                if (f.Parent)
                {
                    Drip(f);
                    if (pool.Admit(f)) ++result.Emitted;
                }
            }
        }
        else if (pool.Admit(Nearby(world,stand,eye,air,daylight(),key,sample,result.Queries)))
            ++result.Emitted;
        return result;
    }
};
}
