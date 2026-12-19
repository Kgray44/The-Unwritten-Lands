#pragma once
#include "ForestAccess.h"
#include "Woodland.h"

namespace Verdant::Biosphere::ForestTiles
{
// Adapt Woodland::Canopy's measured-parent deposition model to the 1 m
// surface. No v8 extent, hardcoded seed, old Count limit or fallback
// population. A missing neighbour invalidates the entire requested patch.
inline constexpr int Samples=33, TextureSide=1025;
using Pixel=std::array<std::uint8_t,4>;
static_assert((Samples-1)*2*Extent+1==TextureSide);

namespace Detail
{
template<class SiteType,class Reader>
std::optional<Woodland::Floor> Read(const Ticket& k,const SiteType& p,double x,double y,const Reader& read)
{
    using Coast::Ramp;
    if (!std::isfinite(p.ElevationM+p.Grade+p.Exposure+p.Solar+p.Moisture+p.Bedrock+
        p.Soil+p.TalusM+p.BankM+p.CurvaturePerM+p.NormalX+p.NormalY+p.Drainage+p.CoastM)) return {};
    Woodland::Floor f;
    const Coast::Field noise{k.Seed,1024.,175.};
    const double pocket=noise.Noise(x,y,5.8,19101);
    const double dx=.34+.52*p.Exposure+.82*p.NormalX;
    const double dy=.48*noise.Noise(x,y,81.,19102)+.82*p.NormalY;
    double light=1.,maple=0.,birch=0.,needles=0.,fallen=0.,juvenile=0.;
    if (!Nearby(k,x,y,Woodland::InfluenceM,read,[&](const Row& r)
    {
        const auto& t=r.Tree;
        const double u=x-t.X,v=y-t.Y,d2=u*u+v*v,rad=r.CrownM;
        const bool spruce=t.Form/100==1,broken=t.Form==103;
        const double age=r.Solid ? .69+.31*r.Growth.Maturity : .19;
        const double canopy=1.-Ramp(.04*rad*rad,1.56*rad*rad,d2);
        light*=1.-canopy*age*(broken ? .49 : spruce ? .89 : t.Form==302 ? .69 : .81);
        const double drift=spruce ? .49 : 1.;
        const double a=u-drift*dx,b=v-drift*dy;
        const double spread=rad*(spruce ? 1.13 : 1.27)+1.21;
        const double deposit=age*(1.-Ramp(.08*spread*spread,spread*spread,a*a+b*b))*
            (1.-Ramp(36.,64.,d2));
        if (spruce) needles+=deposit;
        else if (t.Form/100==2) maple+=deposit;
        else birch+=deposit;
        fallen+=deposit*(broken ? .98 : .06+.13*p.Exposure);
        juvenile+=canopy*double(!r.Solid);
    })) return {};
    if (p.ElevationM<=0. || p.BankM<=0. || p.CoastM<=0.) return f;
    const double ground=Ramp(.32,2.5,p.ElevationM)*Ramp(.25,5.,p.CoastM);
    const double hollow=Ramp(-.04,.06,p.CurvaturePerM);
    const double wash=(1.-Ramp(.1,2.4,p.BankM))*Ramp(.20,.95,p.Drainage);
    const double retention=ground*(1.-Ramp(.32,.86,p.Grade))*(1.-.76*wash)*
        Unit(.82+.21*hollow+.3*pocket-.21*p.Exposure);
    const double mass=retention*1.76/(1.+1.76*(maple+birch+needles));
    f.Shade=1.-light;
    f.Needles=needles*mass;
    f.Maple=maple*mass;
    f.Birch=birch*mass;
    f.Leaves=f.Maple+f.Birch;
    f.Breakage=Unit(fallen)*retention;
    f.Sun=Unit(light*(.42+.58*p.Solar));
    f.Drainage=Unit(1.-p.Drainage); // Woodland dries upward, Terra converges upward
    f.Disturbance=ground*Unit(.67*f.Breakage+.61*wash+.52*Ramp(.04,.57,p.TalusM)+
                             .43*Ramp(.48,.94,p.Exposure)*Ramp(.18,.68,p.Grade));
    f.Duff=Unit((f.Needles+f.Leaves)*(.76+.24*p.Soil)+retention*.17*f.Shade);
    const double shade=Unit(.78*f.Shade+.31*(1.-f.Sun)+.13*hollow-.18*p.Exposure);
    f.Moss=ground*Ramp(.19,.59,p.Moisture)*Unit(.16+.84*shade+.3*pocket)*
           (1.-.62*wash)*(1.-.46*Ramp(.57,1.2,p.Grade));
    f.Lichen=ground*p.Bedrock*(1.-.71*f.Moss)*Unit(.3+.44*p.Exposure+.23*hollow-.24*wash);
    f.Regrowth=Unit(.33*juvenile+2.75*light*f.Shade+.38*f.Breakage)*ground*
               Unit(p.Soil)*(1.-.78*wash);
    return f;
}
}

template<class Source,class Reader>
std::optional<Woodland::Floor> FloorAt(const Ticket& key,const Source& src,
                                      double x,double y,const Reader& read)
{
    if (!src.Current(key) || !(std::abs(x)<=1024. && std::abs(y)<=1024.)) return {};
    const auto p=src.Land.Sample(x,y);
    if (!p) return {};
    const auto f=Detail::Read(key,*p,x,y,read);
    if (!src.Current(key)) return {};
    return f;
}

// 2 m inclusive vertices in row-major +X then +Y. Copy only the first
// 32 per axis except at tile 15, which owns its outermost vertex as well.
class Patch
{
    Ticket Key{};
    int X{},Y{};
    unsigned Done{};
    bool Started{},Failed{};
    std::array<Pixel,Samples*Samples> Data{};
    bool Stop(){Failed=true;return false;}
public:
    bool Begin(const Ticket& k,int x,int y)
    {
        if (Started || Failed || !k.Valid() || !Inside(x,y)) return Stop();
        Started=true;Key=k;X=x;Y=y;
        return true;
    }
    int TileX() const {return X;}
    int TileY() const {return Y;}
    bool Ready() const {return Started && !Failed && Done==Data.size();}
    void Cancel(){Failed=true;}
    template<class Source,class Reader>
    bool Step(const Ticket& k,const Source& src,const Reader& read,unsigned budget)
    {
        return Advance(k,src,read,budget,[](const auto&,const Woodland::Floor& f)
            {return std::optional<Pixel>(Woodland::Channels(f));});
    }
protected:
    template<class Source,class Reader,class Presentation>
    bool Advance(const Ticket& k,const Source& src,const Reader& read,unsigned budget,Presentation map)
    {
        if (Failed || !Started || !(k==Key) || !src.Current(k)) return Stop();
        while (budget && Done<Data.size())
        {
            --budget;
            const double x=TileM*X+2.*(Done%Samples),y=TileM*Y+2.*(Done/Samples);
            const auto p=src.Land.Sample(x,y);
            if (!p) return Stop();
            const auto f=Detail::Read(k,*p,x,y,read);
            if (!f) return Stop();
            const auto adjusted=map(*p,*f);
            if (!adjusted) return Stop();
            Data[Done++]=*adjusted;
        }
        if (!src.Current(k)) return Stop();
        return true;
    }
public:
    std::optional<std::span<const Pixel>> Resolve(const Ticket& k) const
    {
        if (!Ready() || !(k==Key)) return {};
        return std::span<const Pixel>(Data);
    }
};
}
