#pragma once
#include "Ecology.h"
#include "Verdant/Terra/Tile.h"

namespace Verdant::Biosphere
{
// Optional T2 adapter. The owner resolves the immutable tile AND its
// neighbours by complete Terra::Key. Never use a decimated render level for
// Z or treat Protected as permission. Masks still check the whole footprint.
inline Site FromTerra(const Terra::Tile& tile,double x,double y,double crowns)
{
    static_assert(Terra::Format==1 && Terra::Extent==126);
    const auto& key=tile.Id;
    if (!key.Base.Valid() || !key.Settings.Valid() || !key.FormRevision ||
        key.X< -8 || key.X>=8 || key.Y< -8 || key.Y>=8) return {};
    const auto height=tile.Height(x,y);
    if (!height || !std::isfinite(*height)) return {};
    const double u=x-key.X*Terra::Extent,v=y-key.Y*Terra::Extent;
    const int i=std::min(int(u),Terra::Extent-1),j=std::min(int(v),Terra::Extent-1);
    const double a=u-i,b=v-j;
    // Interpolate environmental fields in the same fine triangle. Rock
    // fractions are continuous even when substrate classes change.
    const bool high=a+b>1.;
    const Terra::Sample* corners[]={&tile.At(i+int(high),j+int(high)),&tile.At(i+1,j),&tile.At(i,j+1)};
    const double weights[]={high ? a+b-1. : 1.-a-b,high ? 1.-b : a,high ? 1.-a : b};
    double east=0.,north=0.,laplace=0.,water=0.,wind=0.,temp=0.,rock=0.,soil=0.,area=0.;
    double channel=0.,coast=0.;
    for (int n=0;n<3;++n)
    {
        const double w=weights[n];
        if (!w) continue;
        const auto& s=*corners[n];
        // Missing channel/coast distances are unknown, never "dry".
        if (!s.ChannelM || !s.CoastM || !(*s.ChannelM>=0. && *s.CoastM>=0.) ||
            !std::isfinite(*s.ChannelM+*s.CoastM) ||
            !(s.NormalZ>0. && s.NormalZ<=1. && s.Moisture>=0. && s.Moisture<=1. &&
              s.Exposure>=0. && s.Exposure<=1. && s.AreaM2>0) ||
            !std::isfinite(s.TemperatureC+s.SedimentM+s.TalusM+s.ScourM)) return {};
        east-=w*s.NormalX/s.NormalZ;
        north-=w*s.NormalY/s.NormalZ;
        laplace+=w*s.CurvaturePerM;
        channel+=w*(*s.ChannelM);
        coast+=w*(*s.CoastM);
        water+=w*s.Moisture;
        wind+=w*s.Exposure;
        temp+=w*s.TemperatureC;
        area+=w*s.AreaM2;
        double stone;
        switch (s.Substrate)
        {
            case Terra::Cover::Bedrock: stone=1.;break;
            case Terra::Cover::Scree: stone=.84;break;
            case Terra::Cover::Soil: stone=.14;break;
            case Terra::Cover::Alluvium: stone=.22;break;
            case Terra::Cover::Strand: stone=.03;break;
            default: return {};
        }
        rock+=w*stone;
        soil+=w*Sat(.75-.62*stone+2.*s.SedimentM-2.*s.ScourM);
    }
    auto site=Windward(key.Base.Island,x,y,*height,east,north,laplace,crowns,channel,coast);
    if (!site.Valid()) return {};
    site.Origin=Source::Geographic;
    auto& p=site.Patch;
    p.Stone=Sat(rock);
    p.Soil=Sat(soil);
    p.Water=Sat(water);
    p.Wind=Sat(wind);
    p.Warmth=Ramp(3.,17.,temp);
    // Area is local contributing area in square metres, never flow.
    p.Drainage=Sat(.32+.55*p.Grade+.22*p.Stone-.41*Ramp(1.,17.,area));
    p.Bog=Ramp(.54,.91,p.Water)*(1.-Ramp(.07,.32,p.Grade))*Ramp(.12,1.2,*height);
    p.Wood=Sat(p.Canopy*p.Soil*(1.-Ramp(.33,.71,p.Grade))*Ramp(1.15,3.,*height));
    return site;
}
}
