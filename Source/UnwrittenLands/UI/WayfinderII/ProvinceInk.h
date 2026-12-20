#pragma once
#include "../../Verdant/Ecoregions/DistrictSky.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <vector>

namespace WayfinderII::ProvinceInk
{
namespace Survey=Verdant::Ecoregions::District::Preview;
using Family=Verdant::Ecoregions::Family;
static_assert(Survey::Side==128 && Survey::Horizon::Directions==36);

struct RGB
{
    std::uint8_t R,G,B;
    bool operator==(const RGB&) const=default;
};

// Plain worker output. No retained terrain, seed, family codes or save handle.
struct Print
{
    std::uint64_t Layout=0,Terrain=0;
    std::vector<RGB> Pixels;
    double U=0.,V=0.;
    std::optional<std::array<int,36>> Angles;
};

// Keep the provenance of a measured profile. Comparing only arrival UV
// would let a different terrain with the same starting point reuse it.
struct Profile
{
    std::uint64_t Layout,Terrain;
    Survey::Horizon Ground;
};

template<class Ground,class Continue>
std::optional<Profile> Measure(const Survey::Result& Map,const Verdant::Province::Chart& Chart,
    const Ground& Terrain,const Continue& Keep)
{
    const auto H=Survey::Skyline(Map,Chart,Terrain,false,Keep);
    if (!H || !H->Dry || !Keep()) return {};
    return Profile{Map.Layout,Map.Terrain,*H};
}

namespace Detail
{
struct Tint
{
    double R,G,B;
    Tint operator+(Tint Q) const {return {R+Q.R,G+Q.G,B+Q.B};}
    Tint operator*(double K) const {return {R*K,G*K,B*K};}
    RGB Pack() const
    {
        auto Byte=[](double V){return static_cast<std::uint8_t>(std::clamp(V,0.,255.)+.5);};
        return {Byte(R),Byte(G),Byte(B)};
    }
};
inline Tint Mix(Tint A,Tint B,double Weight)
{
    const double K=std::clamp(Weight,0.,1.);
    return A*(1.-K)+B*K;
}

// Generalized cover, blended across all dry 4 m samples. The preview is
// deliberately less specific than a surveyed map or a habitat key.
inline Tint Ground(Family F)
{
    switch (F)
    {
    case Family::Meadow: case Family::Clearing: return {185,181,116};
    case Family::Riparian: case Family::Marsh: return {109,158,130};
    case Family::Dune: return {225,202,152};
    case Family::Mountain: case Family::RockyCoast: return {159,152,133};
    case Family::Alpine: return {196,193,173};
    case Family::Subalpine: case Family::Storm: return {133,151,112};
    default: return {89,137,105};
    }
}
inline Tint Relief(const Survey::Result& Map,int X,int Y,Tint Cover,bool Beach)
{
    constexpr int N=Survey::Side;
    const auto& P=Map.Cells[Y*N+X];
    const auto Z=[&](int Col,int Row)
    {
        return Map.Cells[std::clamp(Row,0,N-1)*N+std::clamp(Col,0,N-1)].HeightM;
    };
    // Light from the upper left. Derivatives in metres over
    // two 16 m cells. Broad relief survives downscaling.
    const double East=(Z(X+1,Y)-Z(X-1,Y))/32.;
    const double South=(Z(X,Y+1)-Z(X,Y-1))/32.;
    const double Light=(East+South)/std::sqrt(2.*(1.+East*East+South*South));
    const double Shoulder=P.HeightM-.25*(Z(X-2,Y)+Z(X+2,Y)+Z(X,Y-2)+Z(X,Y+2));
    auto Land=Mix(Cover,{180,168,148},(P.Grade-.35)*.92);
    Land=Mix(Land,{230,221,194},(P.HeightM-80.)/175.);
    Land=Land*std::clamp(1.+.38*Light+.009*Shoulder,.66,1.24);
    return Beach ? Mix(Land,{237,211,152},.28) : Land;
}
}

// Consume the existing north-up survey once on the owning worker. Keep()
// binds this read to the same ticket as the host's completion callback.
// Admission, including habitat coverage and spawn safety, stays with Core.
template<class Continue>
std::optional<Print> Paint(const Survey::Result& Map,std::uint64_t Layout,std::uint64_t Terrain,
    const Profile* Arrival,const Continue& Keep)
{
    using namespace Detail;
    constexpr int N=Survey::Side;
    if (!Keep() || !Layout || !Terrain || Layout!=Map.Layout || Terrain!=Map.Terrain ||
        Map.Cells.size()!=N*N || Map.Fine.size()!=16*N*N ||
        !(Map.U>=0. && Map.U<=1. && Map.V>=0. && Map.V<=1.)) return {};
    for (const auto& P:Map.Cells)
        if (P.Land>16 || P.River>16-P.Land || !(std::abs(P.HeightM)<=512.) ||
            P.Grade<0. || !std::isfinite(P.Grade)) return {};

    Print Out;
    Out.Layout=Layout;
    Out.Terrain=Terrain;
    Out.U=Map.U;
    Out.V=Map.V;
    if (Arrival && Arrival->Layout==Layout && Arrival->Terrain==Terrain && Arrival->Ground.Dry)
    {
        // Only the matching arrival, never the opposite comparison site.
        if ((1024.+Arrival->Ground.Y)/2048.!=Map.U || (1024.-Arrival->Ground.X)/2048.!=Map.V) return {};
        for (int Angle:Arrival->Ground.Tenths) if (Angle<0 || Angle>900) return {};
        Out.Angles=Arrival->Ground.Tenths;
    }
    Out.Pixels.reserve(N*N);
    unsigned Total=0;
    for (int Y=0;Y<N;++Y)
    {
        if (!Keep()) return {};
        for (int X=0;X<N;++X)
        {
            const auto& P=Map.Cells[Y*N+X];
            Tint Cover{};
            unsigned Dry=0;
            const int Start=Y*4*(4*N)+X*4;
            for (int I=0;I<16;++I)
            {
                const auto Code=Map.Fine[Start+(I/4)*(4*N)+I%4];
                if (Code>Survey::NonLand) return {};
                if (Code==Survey::NonLand) continue;
                Cover=Cover+Ground(Family(Code));
                ++Dry;
            }
            if (Dry!=P.Land) return {};
            Total+=Dry;

            // Signed coast and channel margins describe landform only.
            // Water tint makes even a narrow surveyed channel legible.
            auto Sea=Mix({25,57,70},{65,114,122},(P.HeightM+26.)/26.);
            if (Dry)
            {
                const double Shore=double(16-Dry-P.River)/16.;
                const auto Land=Relief(Map,X,Y,Cover*(1./Dry),Shore>0.);
                Sea=Mix(Land,Sea,Shore);
            }
            if (P.River) Sea=Mix(Sea,{53,141,160},.44+.56*P.River/16.);
            Out.Pixels.push_back(Sea.Pack());
        }
    }
    if (!Keep() || Total!=Map.Coverage.Land || !Total) return {};
    return Out;
}
}
