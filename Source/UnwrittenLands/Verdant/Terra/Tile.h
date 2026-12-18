#pragma once

#include "../../CoastLandform.h"
#include <array>
#include <bit>
#include <cstdint>
#include <optional>
#include <vector>

namespace Terra
{
// Data for a Core-reviewed proposal only. No save, world or lease owner.
// 126 m = two 63-quad Landscape sections. Origin is the island, +Z up.
// Adjacent tiles include the same last/first vertex. Use signed tile keys.
constexpr int Extent=126,Side=Extent+1;
constexpr unsigned Format=1;
struct Profile
{
    double Relief=1.,Hydraulic=1.,Thermal=1.,Repose=0.68;
    bool Valid() const
    {
        return Relief>=0. && Relief<=1. && Hydraulic>=0. && Hydraulic<=1. &&
            Thermal>=0. && Thermal<=1. && Repose>=.45 && Repose<=1.;
    }
};
struct Source
{
    std::array<Coast::U32,4> World{};
    Coast::Field Island{};
    int Recipe=0;
    Coast::U32 Digest=0,Overlay=0,RecipeHash=0;
    bool Valid() const
    {
        return World!=std::array<Coast::U32,4>{} && Recipe==7 && Digest && Overlay && RecipeHash &&
            Island.Radius>=256. && Island.Radius<=1024. && Island.Relief>=10. && Island.Relief<=150.;
    }
};
struct Key
{
    Source Base;
    Profile Settings;
    int X=0,Y=0;
    Coast::U32 FormRevision=0;
    // Diagnostic only. Keep the actual source, settings and signed index
    // together, including all GUID words. Never identify saves by this hash.
    Coast::U32 Hash() const
    {
        auto h=Coast::Scramble(Format);
        auto add=[&](Coast::U32 v){ h=Coast::Scramble(h^v); };
        for (auto v:Base.World) add(v);
        add(Base.Island.Seed); add(Base.Recipe); add(Base.Digest); add(Base.Overlay); add(Base.RecipeHash);
        for (double d:{Base.Island.Radius,Base.Island.Relief,Settings.Relief,
             Settings.Hydraulic,Settings.Thermal,Settings.Repose})
        {
            const auto bits=std::bit_cast<std::uint64_t>(d);
            add(Coast::U32(bits)); add(Coast::U32(bits>>32));
        }
        add(X); add(Y); add(FormRevision);
        return h;
    }
};

// Coverage (including the entire affected cell/footprint) is supplied
// by the owner. Unknown clearance protects the sample. Distances are
// unsigned metres. No water contact or flux is inferred from a proxy.
struct Boundary
{
    double FloorM=0.;
    bool Valid=false,Cleared=false;
    std::optional<double> CoastM,ChannelM,WaterM;
    bool Usable() const
    {
        auto distance=[](auto v){ return !v || (*v>=0. && std::isfinite(*v)); };
        return Valid && std::isfinite(FloorM) && std::abs(FloorM)<=10000. &&
            distance(CoastM) && distance(ChannelM) && distance(WaterM);
    }
};

enum class Rock : unsigned char { Slate, Sandstone, Quartzite };
enum class Cover : unsigned char { Bedrock, Soil, Scree, Alluvium, Strand };
struct Form
{
    double OffsetM=0.,Hardness=.5;
    Rock Bed=Rock::Slate;
};
struct Sample
{
    double ElevationM=0.,BaseM=0.,SedimentM=0.,TalusM=0.,ScourM=0.;
    double NormalX=0.,NormalY=0.,NormalZ=1.,SlopeRad=0.,CurvaturePerM=0.;
    std::optional<double> AspectRad,CoastM,ChannelM,WaterM;
    // Local contributing area (m² over eight edges), never discharge.
    int AreaM2=0,DownX=0,DownY=0;
    double Moisture=0.,Exposure=0.,TemperatureC=0.;
    Rock Geology=Rock::Slate;
    Cover Substrate=Cover::Soil;
    bool Protected=true;
    bool operator==(const Sample&) const=default;
};

struct Tile
{
    Key Id;
    std::vector<Sample> Sites;
    bool Valid() const { return Sites.size()==Side*Side; }
    const Sample& At(int i,int j) const { return Sites[j*Side+i]; }

    // Sample the original triangle split in island metres. Both owners
    // visit the same two endpoints in the same order on a shared edge.
    // Computing the far weight as (1+t)-1 can round differently from t.
    template<class Visit>
    bool VisitTriangle(double x,double y,const Visit& visit) const
    {
        if (!Valid() || Id.X< -8 || Id.X>=8 || Id.Y< -8 || Id.Y>=8) return false;
        x-=Id.X*Extent; y-=Id.Y*Extent;
        if (!(x>=0. && x<=Extent && y>=0. && y<=Extent)) return false;
        const int i=std::min(int(x),Extent-1),j=std::min(int(y),Extent-1);
        const double u=x-i,v=y-j;
        auto add=[&](int a,int b,double w){ return w==0. || visit(At(a,b),w); };
        if (u==0. || u==1.)
            return add(i+int(u),j,1.-v) && add(i+int(u),j+1,v);
        if (v==0. || v==1.)
            return add(i,j+int(v),1.-u) && add(i+1,j+int(v),u);
        if (u+v<=1.)
            return add(i,j,1.-(u+v)) && add(i+1,j,u) && add(i,j+1,v);
        return add(i+1,j+1,u+v-1.) && add(i+1,j,1.-v) && add(i,j+1,1.-u);
    }

private:
    template<class Value>
    std::optional<double> Interpolate(double x,double y,const Value& value) const
    {
        double result=0.;
        if (!VisitTriangle(x,y,[&](const Sample& s,double w)
        {
            result+=w*value(s);
            return std::isfinite(result);
        })) return {};
        return result;
    }
public:
    // The 1 m proposal lattice is a preview. It cannot resolve the
    // finer 25 cm carved bed and must not replace a ground query.
    std::optional<double> Height(double x,double y) const
    {
        return Interpolate(x,y,[](const Sample& s){return s.ElevationM;});
    }

    // Only propose the residual over Core's actual local triangle.
    // Caller owns identity, authorisation and the exact protected floor.
    // A zero change preserves sub-metre channels, even between samples.
    std::optional<double> OffsetM(double x,double y) const
    {
        return Interpolate(x,y,[](const Sample& s)
        {
            return s.Protected ? 0. : s.ElevationM-s.BaseM;
        });
    }
};

// Native import with a fixed sea datum and Scale=(100,100,100). No
// tile-local normalization or clipping. Half an LSB is 3.90625 mm.
inline std::optional<std::uint16_t> Encode(double height)
{
    const double value=32768.+std::round(128.*height);
    if (!(value>=0. && value<=65535.)) return {};
    return std::uint16_t(value);
}
inline double Decode(std::uint16_t sample) { return (int(sample)-32768)/128.; }
}
