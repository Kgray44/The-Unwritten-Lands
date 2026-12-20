#pragma once
#include "DistrictPreview.h"

namespace Verdant::Ecoregions::District::Preview
{
// Geometry-only reference, not rendered visibility. At the arrival and
// its uncensored opposite, sample the same immutable terrain. No trees,
// atmospheric occlusion, live stage, collision or camera changes.
struct Horizon
{
    static constexpr int Directions=36;
    std::array<int,Directions> Tenths{};
    std::array<unsigned,Directions> RangeM{};
    double X=0.,Y=0.,ElevationM=0.,Exposure=0.,Solar=0.,Moisture=0.;
    ClimateNormals Climate{};
    unsigned DryNeighbours=0;
    double Relief32M=0.; // centre minus mean dry elevations at 32 m
    bool Dry=false;
};

template<class Ground,class Continue>
std::optional<Horizon> Skyline(const Result& Map,const Province::Chart& Chart,
    const Ground& Land,bool Holdout,const Continue& Keep)
{
    const auto Current=[&]{
        return Keep() && Land.Valid() && Land.Seed()==Chart.Seed &&
            Map.Layout && Map.Layout==Land.ChartSignature() && Map.Layout==Chart.Signature() &&
            Map.Terrain && Map.Terrain==Land.Digest();
    };
    if (!Current()) return {};
    Horizon H;
    H.X=Holdout ? -Chart.Start.X : Chart.Start.X;
    H.Y=Holdout ? -Chart.Start.Y : Chart.Start.Y;
    const auto S=Land.Sample(H.X,H.Y);
    if (!S || S->X!=H.X || S->Y!=H.Y || !std::isfinite(S->ElevationM+S->BankM+S->CoastM))
        return {};
    H.ElevationM=S->ElevationM;
    if (S->ElevationM<=0. || S->BankM<=0. || S->CoastM<=0.)
    {
        if (!Current()) return {};
        return H;
    }
    const auto SiteHere=At(*S,Context{Chart.Affinity(H.X,H.Y)});
    if (!Valid(SiteHere)) return {};
    H.Dry=true;
    H.Climate=Normals(SiteHere);
    H.Exposure=S->Exposure; H.Solar=S->Solar; H.Moisture=S->Moisture;
    constexpr double Circle=6.283185307179586;
    const double Eye=S->ElevationM+1.60;
    for (int D=0;D<Horizon::Directions;++D)
    {
        if (!Keep()) return {};
        const double A=D*Circle/Horizon::Directions;
        const double U=std::cos(A),V=std::sin(A);
        double Best=0.; // unobstructed horizon is level
        for (unsigned M=4;M<=1024;M+=4)
        {
            const double X=H.X+M*U,Y=H.Y+M*V;
            if (std::abs(X)>1024. || std::abs(Y)>1024.) break;
            const auto Q=Land.Sample(X,Y);
            if (!Q || Q->X!=X || Q->Y!=Y || !std::isfinite(Q->ElevationM+Q->BankM+Q->CoastM))
                return {};
            if (M==32 && Q->CoastM>0. && Q->BankM>0. && Q->ElevationM>0.)
            {
                ++H.DryNeighbours;
                H.Relief32M+=H.ElevationM-Q->ElevationM;
            }
            const double Rise=(Q->ElevationM-Eye)/M;
            if (Rise>Best) { Best=Rise; H.RangeM[D]=M; }
        }
        H.Tenths[D]=int(std::lround(std::atan(Best)*3600./Circle));
    }
    if (H.DryNeighbours) H.Relief32M/=H.DryNeighbours;
    if (!Current()) return {};
    return H;
}

struct SkyDifference
{
    double NorthUpDegrees=0.,BestTurnDegrees=0.;
    unsigned Turn=0;
};

// Mean absolute angular error. A fixed rotation of the same view does
// not establish a new silhouette. Return the residual after alignment.
inline std::optional<SkyDifference> CompareSky(const Horizon& A,const Horizon& B)
{
    if (!A.Dry || !B.Dry) return {};
    constexpr unsigned N=Horizon::Directions;
    SkyDifference Out;
    for (unsigned T=0;T<N;++T)
    {
        int Sum=0;
        for (unsigned I=0;I<N;++I) Sum+=std::abs(A.Tenths[I]-B.Tenths[(I+T)%N]);
        const double Error=Sum/(10.*N);
        if (!T) Out.NorthUpDegrees=Error;
        if (!T || Error<Out.BestTurnDegrees) {Out.BestTurnDegrees=Error; Out.Turn=T;}
    }
    return Out;
}
}
