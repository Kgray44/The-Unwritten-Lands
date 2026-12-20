#pragma once
#include "../Province.h"
#include "DistrictSurvey.h"

namespace Verdant::Ecoregions::District::Preview
{
static_assert(District::Revision==3 && Province::Revision==1 &&
    Province::ExtentM==1024 && SurveySide==512 && FamilyCount==16);

inline constexpr int Side=128;
inline constexpr unsigned NonLand=FamilyCount;
using Histogram=std::array<unsigned,5>;

// Physical face grade at the 4 m sample centre, rise/run, not climate
// slope, capsule support, or the maximum over the underlying 1 m faces.
inline constexpr unsigned Band(double Grade)
{
    return unsigned(Grade>.25)+unsigned(Grade>.52)+unsigned(Grade>.80)+unsigned(Grade>1.25);
}

struct Cell
{
    unsigned Dominant=NonLand, Votes=0, Land=0, River=0;
    double HeightM=0.,Grade=0.; // all 16 elevations, dry grades only
    bool operator==(const Cell&) const=default;
};

struct Result
{
    Inventory Coverage;
    std::uint64_t Layout=0,Terrain=0,Arrangement=0,MapSignature=0;
    std::array<std::uint64_t,FamilyCount> Footprints{};
    unsigned Missed=0; // dominant at 4 m but disappears at 16 m
    Histogram Slopes{};
    std::array<Histogram,FamilyCount> FamilySlopes{};
    std::array<unsigned,FamilyCount> Visible{};
    double U=0.,V=0.;
    std::vector<Cell> Cells;
    std::vector<std::uint8_t> Fine; // north-up, one family or NonLand per 4 m sample
};

struct Difference
{
    unsigned SharedLand=0,ChangedFamily=0,ChangedLandMask=0;
    std::array<unsigned,FamilyCount> SharedFamily{};
};

inline std::optional<Difference> Compare(const Result& A,const Result& B)
{
    if (A.Fine.size()!=SurveyCount || B.Fine.size()!=SurveyCount) return {};
    Difference D{};
    for (int I=0;I<SurveyCount;++I)
    {
        const auto L=A.Fine[I],R=B.Fine[I];
        if (L>NonLand || R>NonLand) return {};
        if (L==NonLand || R==NonLand) { D.ChangedLandMask+=L!=R; continue; }
        ++D.SharedLand;
        if (L!=R) ++D.ChangedFamily;
        else ++D.SharedFamily[L];
    }
    return D;
}

namespace Raster
{
// +X north, +Y east, matching the ordinary instrument bearings. Survey
// traverses X first and starts at the southwest corner.
inline constexpr int Index(int K,int Scale)
{
    return (SurveySide/Scale-1-(K%SurveySide)/Scale)*(SurveySide/Scale)+(K/SurveySide)/Scale;
}

inline constexpr std::uint64_t Initial=14695981039346656037ull;
inline void Fold(std::uint64_t& H,unsigned Value)
{
    H=(H^Value)*1099511628211ull;
}

struct Point : Site { double Grade; };

template<class Ground,class Continue>
struct Reader
{
    const Province::Chart& Chart;
    const Ground& Terrain;
    const Continue& Keep;
    Result& Out;

    std::optional<Point> operator()(int X,int Y) const
    {
        if (X==Metres(0) && !Keep()) return {};
        const auto S=Terrain.At(X,Y);
        if (!S || S->X!=X || S->Y!=Y || !(S->Grade>=0.) ||
            !std::isfinite(S->Grade+S->ElevationM+S->CoastM+S->BankM)) return {};
        const int K=((Y+1022)/4)*SurveySide+(X+1022)/4;
        auto& P=Out.Cells[Index(K,4)];
        P.HeightM+=S->ElevationM/16.;
        // Signed terrain margin only. No claim of instantaneous water depth.
        if (S->CoastM>0. && S->BankM<0.) ++P.River;
        return Point{At(*S,Context{Chart.Affinity(X,Y)}),S->Grade};
    }

    void OnDominant(int K,const Point& S,Family Lead) const
    {
        auto& P=Out.Cells[Index(K,4)];
        ++P.Land;
        P.Grade+=S.Grade;
        const unsigned I=unsigned(Lead),B=Band(S.Grade);
        ++Out.Slopes[B];
        ++Out.FamilySlopes[I][B];
        const int Address=Index(K,1);
        Out.Fine[Address]=std::uint8_t(I);
        Fold(Out.Footprints[I],unsigned(Address));
    }
};

inline void Reduce(Result& Out)
{
    // Hash the observed labels in fixed spatial order. Never inject a
    // seed or ticket into these two comparisons of realized geography.
    Out.Arrangement=Initial;
    Out.MapSignature=Initial;
    for (auto Code:Out.Fine) Fold(Out.Arrangement,Code);
    for (int I=0;I<Side*Side;++I)
    {
        auto& P=Out.Cells[I];
        std::array<unsigned,FamilyCount> Counts{};
        const int Corner=(I/Side)*4*SurveySide+4*(I%Side);
        for (int J=0;J<16;++J)
        {
            const auto Code=Out.Fine[Corner+(J/4)*SurveySide+J%4];
            if (Code<FamilyCount) ++Counts[Code];
        }
        if (P.Land)
        {
            P.Grade/=P.Land;
            const auto Best=std::max_element(Counts.begin(),Counts.end());
            P.Dominant=unsigned(Best-Counts.begin()); // lower profile index wins a tie
            P.Votes=*Best;
            ++Out.Visible[P.Dominant];
        }
        Fold(Out.MapSignature,P.Dominant);
        Fold(Out.MapSignature,P.Land);
        Fold(Out.MapSignature,P.River);
    }
    for (unsigned I=0;I<FamilyCount;++I)
        if (Out.Coverage.Regions[I].Dominant && !Out.Visible[I]) Out.Missed|=1u<<I;
}
}

// Use once on the owning worker, with the unchanged retained generation
// draft. A missing result is a cancellation or invalid source. A valid
// result keeps habitat failures for diagnosis. Require Coverage.Complete()
// before habitat admission and inspect Missed separately for map loss.
template<class Ground,class Continue>
std::optional<Result> Read(const Province::Chart& Chart,const Ground& Terrain,const Continue& Keep)
{
    if (!Keep() || !Terrain.Valid() || Chart.Seed!=Terrain.Seed() ||
        !(std::abs(Chart.Start.X)<=1024. && std::abs(Chart.Start.Y)<=1024.)) return {};
    unsigned Mask=0;
    for (const auto& A:Chart.Districts)
    {
        if (A.Family>=FamilyCount || !(A.RadiusM>0. && A.RadiusM<=2048.) ||
            !(std::abs(A.Centre.X)<=1024. && std::abs(A.Centre.Y)<=1024.)) return {};
        Mask|=1u<<A.Family;
    }
    if (Mask!=(1u<<FamilyCount)-1) return {};
    Result Out{};
    Out.Layout=Chart.Signature();
    Out.Terrain=Terrain.Digest();
    if (!Out.Layout || !Out.Terrain || Out.Layout!=Terrain.ChartSignature()) return {};
    Out.U=(1024.+Chart.Start.Y)/2048.;
    Out.V=(1024.-Chart.Start.X)/2048.;
    Out.Cells.resize(Side*Side);
    Out.Fine.assign(SurveyCount,std::uint8_t(NonLand));
    Out.Footprints.fill(Raster::Initial);
    const auto Surveyed=Survey(Raster::Reader<Ground,Continue>{Chart,Terrain,Keep,Out});
    if (!Surveyed || !Keep()) return {};
    Out.Coverage=*Surveyed;
    Raster::Reduce(Out);
    if (!Keep() || !Terrain.Valid() || Out.Layout!=Chart.Signature() ||
        Out.Layout!=Terrain.ChartSignature() || Out.Terrain!=Terrain.Digest() ||
        Chart.Seed!=Terrain.Seed()) return {};
    return Out;
}
}
