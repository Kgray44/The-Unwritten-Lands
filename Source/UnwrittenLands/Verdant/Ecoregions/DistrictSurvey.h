#pragma once
#include "District.h"
#include <vector>

namespace Verdant::Ecoregions::District
{
// Offline qualification on global 4 m sample centres. This is a presence
// test, not a placement grant or proof that any corridor is traversable.
inline constexpr int SurveySide=512;
inline constexpr int SurveyCount=SurveySide*SurveySide;
inline constexpr int Metres(int Cell) { return Cell*4-1022; }

struct Witness
{
    int X=0,Y=0;
    float Weight=0.,Margin=0.;
};

struct Extent
{
    unsigned Dominant=0,Strong=0,Components=0,Largest=0,LongestM=0,Chosen=0;
    // The same connected patch must satisfy both dimensions.
    bool Substantial=false;
    Witness Centre{},Alternate{};
    double WeightedM2=0.;
};

struct Inventory
{
    std::array<Extent,FamilyCount> Regions{};
    unsigned Land=0,Hills=0,WoodedHills=0,Transitions=0;
    std::uint32_t Missing=0,Undersized=0;
    bool Complete() const { return Land && !Missing && !Undersized; }
};

// Keep a non-trivial land area even for long, narrow margins. These are
// first-edition trial minima. Record insufficiency instead of silently
// rerolling the world or inflating an anchor in the survey.
inline constexpr bool Narrow(Family F)
{
    return F==Family::Riparian || F==Family::Marsh || F==Family::RockyCoast ||
        F==Family::Dune || F==Family::CoastalWood;
}
inline constexpr unsigned AreaMinM2(Family F) { return Narrow(F) ? 768u : 4096u; }
inline constexpr unsigned SpanMinM(Family F) { return Narrow(F) ? 24u : 48u; }

inline Family Leading(const Community& C)
{
    return Family(std::max_element(C.Weights.begin(),C.Weights.end())-C.Weights.begin());
}

// Lookup(x,y) supplies an optional District::Site from ONE complete
// immutable chart and terrain. A missing tile invalidates the entire pass.
// Always supply the signed surface for water too so absence isn't mistaken
// for an ocean pixel. Use on a worker after terrain completion only.
template<class Lookup>
std::optional<Inventory> Survey(const Lookup& Read,const Profiles& P=Defaults)
{
    if (!P.Valid()) return {};
    struct Pixel
    {
        std::uint8_t Lead=std::uint8_t(Family::Count);
        bool Strong=false,Seen=false;
        float Weight=0.f,Margin=0.f;
    };
    Inventory Out;
    std::vector<Pixel> Raster(SurveyCount);
    for (int K=0;K<SurveyCount;++K)
    {
        const int X=Metres(K%SurveySide),Y=Metres(K/SurveySide);
        const auto S=Read(X,Y);
        if (!S || S->X!=X || S->Y!=Y || !std::isfinite(S->ElevationM+S->CoastM+S->BankM)) return {};
        if (S->ElevationM<=0. || S->CoastM<0. || S->BankM<0.) continue;
        const auto C=Sample(*S,P);
        if (!C) return {};
        ++Out.Land;
        const auto Lead=Leading(*C);
        const auto I=unsigned(Lead);
        // Optional worker readback reuses this exact classification.
        if constexpr (requires { Read.OnDominant(K,*S,Lead); })
            Read.OnDominant(K,*S,Lead);
        auto& B=Raster[K];
        B.Lead=std::uint8_t(I);
        B.Weight=C->Weights[I];
        float Second=0.;
        for (unsigned J=0;J<FamilyCount;++J)
        {
            Out.Regions[J].WeightedM2+=16.*C->Weights[J];
            if (J!=I) Second=std::max(Second,C->Weights[J]);
        }
        B.Margin=B.Weight-Second;
        B.Strong=B.Weight>=.40f && B.Margin>=.10f;
        ++Out.Regions[I].Dominant;
        if (B.Strong) ++Out.Regions[I].Strong;
        if (B.Margin<.16f && Second>=.19f) ++Out.Transitions;
        if (S->ElevationM>=24. && S->ElevationM<Normals(*S).TreelineM &&
            S->LandscapeGrade>=.12 && S->LandscapeGrade<=.80)
        {
            ++Out.Hills;
            Out.WoodedHills+=C->Density>=.35f && C->Closure>=.32f;
        }
    }

    std::vector<int> Queue;
    Queue.reserve(SurveyCount);
    for (int Start=0;Start<SurveyCount;++Start)
    {
        auto& First=Raster[Start];
        if (!First.Strong || First.Seen) continue;
        auto& E=Out.Regions[First.Lead];
        const auto F=Family(First.Lead);
        ++E.Components;
        Queue.clear();
        Queue.push_back(Start);
        First.Seen=true;
        unsigned Span=0;
        Witness Centre;
        for (std::size_t I=0;I<Queue.size();++I)
        {
            const int K=Queue[I];
            const int X=K%SurveySide,Y=K/SurveySide;
            const auto Match=[&](int N){
                return Raster[N].Strong && Raster[N].Lead==First.Lead;
            };
            const auto Include=[&](int N){
                if (Match(N) && !Raster[N].Seen)
                {
                    Raster[N].Seen=true;
                    Queue.push_back(N);
                }
            };
            if (X>0) Include(K-1);
            if (X+1<SurveySide) Include(K+1);
            if (Y>0) Include(K-SurveySide);
            if (Y+1<SurveySide) Include(K+SurveySide);
            // Count each uninterrupted horizontal and vertical line once.
            if (!X || !Match(K-1))
            {
                int L=0;
                while (X+L+1<SurveySide && Match(K+L+1)) ++L;
                Span=std::max(Span,unsigned(4*L));
            }
            if (!Y || !Match(K-SurveySide))
            {
                int L=0;
                while (Y+L+1<SurveySide && Match(K+(L+1)*SurveySide)) ++L;
                Span=std::max(Span,unsigned(4*L));
            }
            const auto& B=Raster[K];
            if (B.Margin>Centre.Margin) Centre={Metres(X),Metres(Y),B.Weight,B.Margin};
        }
        const auto Cells=unsigned(Queue.size());
        const bool Meets=Cells*16>=AreaMinM2(F) && Span>=SpanMinM(F);
        E.LongestM=std::max(E.LongestM,Span);
        const bool Replace=Meets!=E.Substantial ? Meets : Cells>E.Chosen;
        if (Replace)
        {
            E.Chosen=Cells;
            E.Centre=Centre;
            E.Alternate={};
            for (int K:Queue)
            {
                const int X=Metres(K%SurveySide),Y=Metres(K/SurveySide);
                const auto& B=Raster[K];
                if (B.Margin>E.Alternate.Margin && std::hypot(X-Centre.X,Y-Centre.Y)>=32.)
                    E.Alternate={X,Y,B.Weight,B.Margin};
            }
        }
        E.Largest=std::max(E.Largest,Cells);
        E.Substantial|=Meets;
    }
    for (unsigned I=0;I<FamilyCount;++I)
    {
        if (!Out.Regions[I].Dominant) Out.Missing|=1u<<I;
        else if (!Out.Regions[I].Substantial) Out.Undersized|=1u<<I;
    }
    return Out;
}
}
