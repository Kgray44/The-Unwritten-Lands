#pragma once
#include "DistrictBar.h"
#include "DistrictComposition.h"
#include <bitset>

namespace Verdant::Ecoregions::District::Bar
{
// Read-only preview refinement. No extra biome, channel geometry, water
// level or UI palette. Work on the retained worker draft only.
struct DetailPixel
{
    unsigned Index=0;
    std::array<Preview::Portions,16> Blocks{}; // 4 by 4 north-up, 1 m centres in each 4 m block
    unsigned BetweenLand=0,BetweenControl=0;
};

struct DetailMap
{
    std::uint64_t Layout,Terrain,BaseMap;
    std::vector<DetailPixel> Pixels;
};

namespace DetailRaster
{
inline constexpr int Side=Preview::Side;
using Mask=std::bitset<Side*Side>;
inline constexpr int Col(double Y) {return std::clamp(int((1024.+Y)/16.),0,Side-1);}
inline constexpr int Row(double X) {return std::clamp(int((1024.-X)/16.),0,Side-1);}

// For a straight segment between paired stations each projected extremum
// lies at a corner. Mark conservative rectangles, then deduplicate pixels.
inline Mask Select(const Frame& F)
{
    Mask Selected;
    for (std::size_t J=1;J<F.Side.size();++J)
    {
        int R0=Side,C0=Side,R1=-1,C1=-1;
        for (auto I:{J-1,J})
        for (bool Outer:{false,true})
        {
            const auto& S=Outer ? F.Side[I] : F.Main[I];
            const double D=Outer ? 12. : -12.;
            const int R=Row(S.X+D*F.Across.X),C=Col(S.Y+D*F.Across.Y);
            R0=std::min(R0,R); R1=std::max(R1,R);
            C0=std::min(C0,C); C1=std::max(C1,C);
        }
        for (int R=R0;R<=R1;++R)
        for (int C=C0;C<=C1;++C) Selected.set(R*Side+C);
    }
    return Selected;
}

struct Ink { unsigned Code; bool River,Between; };

template<class Reader>
std::optional<DetailPixel> Draw(unsigned Index,const Reader& Read)
{
    if (Index>=Side*Side) return {};
    DetailPixel Pixel{};
    Pixel.Index=Index;
    const double North=1024.-16.*(Index/Side),West=16.*(Index%Side)-1024.;
    for (unsigned R=0;R<16;++R)
    for (unsigned C=0;C<16;++C)
    {
        const auto SamplePoint=Read(North-R-.5,West+C+.5);
        if (!SamplePoint || SamplePoint->Code>Preview::NonLand) return {};
        auto& Block=Pixel.Blocks[4*(R/4)+C/4];
        if (SamplePoint->Code==Preview::NonLand)
        {
            if (SamplePoint->River) ++Block.River;
            else ++Block.Sea;
        }
        else
        {
            if (SamplePoint->River) return {};
            Pixel.BetweenLand+=SamplePoint->Between;
            ++Block.Land;
            ++Block.Counts[SamplePoint->Code];
        }
    }
    return Pixel;
}
}

// Match the existing 4 m dry classification. Between is geometric.
// No dry sample or river tint constitutes a clearance or flow grant.
template<class Continue>
std::optional<DetailMap> Refine(const Province::Chart& Chart,const T::Ground& G,
    const Preview::Result& Base,const Continue& Keep)
{
    if (!Keep() || G.Seed()!=Chart.Seed || Base.Layout!=Chart.Signature() ||
        Base.Layout!=G.ChartSignature() || Base.Terrain!=G.Digest() ||
        Base.Fine.size()!=SurveyCount || Base.Cells.size()!=Preview::Side*Preview::Side) return {};
    const auto F=Bind(G);
    if (!F) return {};
    const auto Selected=DetailRaster::Select(*F);
    DetailMap Out{Base.Layout,Base.Terrain,Base.MapSignature,{}};
    Out.Pixels.reserve(Selected.count());
    for (unsigned I=0;I<Selected.size();++I)
    {
        if (!Selected[I]) continue;
        if (!Keep() || !Preview::Composition(Base,I)) return {};
        auto Pixel=DetailRaster::Draw(I,[&](double X,double Y)->std::optional<DetailRaster::Ink>{
            const auto S=G.Sample(X,Y);
            if (!S || !std::isfinite(S->CoastM+S->BankM+S->ElevationM)) return {};
            if (S->ElevationM<=0. || S->CoastM<=0. || S->BankM<=0.)
                return DetailRaster::Ink{Preview::NonLand,S->CoastM>0. && S->BankM<0.,false};
            const auto C=Sample(At(*S,{Chart.Affinity(X,Y)}));
            if (!C) return {};
            return DetailRaster::Ink{unsigned(Leading(*C)),false,F->Locate(X,Y)==Zone::Between};
        });
        if (!Pixel) return {};
        for (unsigned J=0;J<16;++J)
        {
            const unsigned R=4*(I/Preview::Side)+J/4,C=4*(I%Preview::Side)+J%4;
            if (Base.Fine[R*SurveySide+C]!=Preview::NonLand &&
                F->Locate(Metres(SurveySide-1-R),Metres(C))==Zone::Between)
                ++Pixel->BetweenControl;
        }
        Out.Pixels.push_back(*Pixel);
    }
    if (!Keep() || !G.Valid() || G.Seed()!=Chart.Seed || Out.Layout!=Chart.Signature() ||
        Out.Layout!=G.ChartSignature() || Out.Terrain!=G.Digest()) return {};
    return Out;
}

// A single 16 m linear RGB pixel or its sixteen 4 m blocks. Includes
// coverage of channel and sea exactly once. Core owns colours and relief.
inline std::optional<Preview::Linear> Mix(const DetailPixel& Pixel,const Preview::Palette& Palette,
    Preview::Linear River,Preview::Linear Sea,std::optional<unsigned> Block={})
{
    if (Block && *Block>=16) return {};
    Preview::Linear Out{};
    const double Total=Block ? 16. : 256.;
    for (unsigned I=0;I<16;++I)
    {
        if (Block && *Block!=I) continue;
        const auto& P=Pixel.Blocks[I];
        if (P.Land>16 || P.River>16 || P.Sea>16 || P.Land+P.River+P.Sea!=16) return {};
        if (!P.Land && std::any_of(P.Counts.begin(),P.Counts.end(),[](unsigned N){return N!=0;})) return {};
        const auto Land=Preview::DryMix(P,Palette);
        if (P.Land && !Land) return {};
        for (unsigned K=0;K<3;++K)
        {
            const double C=((Land ? (*Land)[K]*P.Land : 0.)+River[K]*P.River+Sea[K]*P.Sea)/Total;
            if (!(River[K]>=0. && Sea[K]>=0. && std::isfinite(C+Out[K]))) return {};
            Out[K]+=C;
        }
    }
    return Out;
}
}
