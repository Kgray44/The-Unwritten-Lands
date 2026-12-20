#pragma once
#include "DistrictPreview.h"
#include <span>

namespace Verdant::Ecoregions::District::Preview
{
// Worker diagnostics on a retained Read result only. Strong connected
// area and axial span remain the Survey's independent admission tests.
struct Pattern
{
    std::array<unsigned,FamilyCount> Area{},Interior{};
    // Each orthogonal contact counted once, low code first. Metres of
    // raster edge, not a fitted perimeter. Keep dry/wet borders separate.
    std::array<std::array<unsigned,FamilyCount>,FamilyCount> BorderM{};
    std::array<unsigned,FamilyCount> WaterM{};
    unsigned Pairs=0,NoInterior=0,Missing=0,Undersized=0,Missed=0;
    std::uint64_t Arrangement=0;
};

inline std::optional<Pattern> Measure(const Result& R)
{
    if (R.Fine.size()!=SurveyCount) return {};
    Pattern P{};
    P.Missing=R.Coverage.Missing;
    P.Undersized=R.Coverage.Undersized;
    P.Missed=R.Missed;
    P.Arrangement=Raster::Initial;
    constexpr int N=SurveySide;
    auto Edge=[&](unsigned A,unsigned B){
        if (A==B) return;
        if (A>B) std::swap(A,B);
        if (B==NonLand) P.WaterM[A]+=4;
        else
        {
            auto& M=P.BorderM[A][B];
            P.Pairs+=M==0;
            M+=4;
        }
    };
    unsigned Dry=0;
    for (int K=0;K<SurveyCount;++K)
    {
        const unsigned A=R.Fine[K];
        if (A>NonLand) return {};
        Raster::Fold(P.Arrangement,A);
        const int X=K%N,Y=K/N;
        if (X) Edge(A,R.Fine[K-1]);
        if (Y) Edge(A,R.Fine[K-N]);
        if (A==NonLand) continue;
        ++P.Area[A];
        ++Dry;
        // Three complete 4 m rings in the Manhattan metric. A narrow
        // corridor can have area yet lack an interior. No opposite-edge wrap.
        if (X<3 || Y<3 || X>=N-3 || Y>=N-3) continue;
        bool Inside=true;
        for (int J=-3;J<=3 && Inside;++J)
        {
            const int Half=3-std::abs(J);
            for (int I=-Half;I<=Half;++I)
                if (R.Fine[K+I+J*N]!=A) {Inside=false;break;}
        }
        P.Interior[A]+=Inside;
    }
    if (P.Arrangement!=R.Arrangement || Dry!=R.Coverage.Land) return {};
    for (unsigned I=0;I<FamilyCount;++I)
    {
        if (R.Coverage.Regions[I].Dominant!=P.Area[I]) return {};
        if (P.Area[I] && !P.Interior[I]) P.NoInterior|=1u<<I;
    }
    return P;
}

struct Variation
{
    Pattern First,Second;
    Difference Aligned;
    // Mirror columns before rotating clockwise. Index 0 is the raw pair.
    unsigned BestTransform=0,BestDifferent=0;
    unsigned PairsLost=0,PairsAdded=0;
    double AreaDistance=0.;
    bool SameFamilySet=false;
};

inline std::optional<Variation> Contrast(const Result& A,const Result& B)
{
    const auto X=Measure(A),Y=Measure(B);
    if (!X || !Y || !A.Coverage.Land || !B.Coverage.Land) return {};
    const auto Raw=Compare(A,B);
    if (!Raw) return {};
    Variation V{};
    V.First=*X; V.Second=*Y; V.Aligned=*Raw;
    V.SameFamilySet=true;
    for (unsigned I=0;I<FamilyCount;++I)
    {
        V.SameFamilySet&=bool(X->Area[I])==bool(Y->Area[I]);
        V.AreaDistance+=.5*std::abs(double(X->Area[I])/A.Coverage.Land-
                                    double(Y->Area[I])/B.Coverage.Land);
        for (unsigned J=I+1;J<FamilyCount;++J)
        {
            const bool Was=X->BorderM[I][J]!=0,Now=Y->BorderM[I][J]!=0;
            V.PairsLost+=Was && !Now;
            V.PairsAdded+=Now && !Was;
        }
    }
    // Compare actual labels, not seed-bearing layout hashes. A moved
    // coast counts, so shrinking the overlap cannot improve this score
    // by removing every shared land cell from the denominator.
    V.BestDifferent=Raw->ChangedFamily+Raw->ChangedLandMask;
    constexpr int N=SurveySide;
    for (unsigned T=1;T<8 && V.BestDifferent;++T)
    {
        unsigned Changes=0;
        for (int K=0;K<SurveyCount && Changes<V.BestDifferent;++K)
        {
            int U=K%N,W=K/N;
            if (T>=4) U=N-1-U;
            for (unsigned Turn=0;Turn<(T%4);++Turn)
            {
                const int Old=U;
                U=N-1-W; W=Old;
            }
            Changes+=A.Fine[K]!=B.Fine[W*N+U];
        }
        if (Changes<V.BestDifferent) {V.BestDifferent=Changes; V.BestTransform=T;}
    }
    return V;
}

// Compare the same immutable required roster against BOTH observed sets.
// Codes are scoped by the caller (one species, form or feature domain per
// call). An empty requirement list cannot certify unmeasured content.
struct Contents
{
    std::vector<unsigned> MissingFirst,MissingSecond,ExtraFirst,ExtraSecond;
    bool Same=false;
    bool Complete() const
    {
        return Same && MissingFirst.empty() && MissingSecond.empty() &&
            ExtraFirst.empty() && ExtraSecond.empty();
    }
};

inline std::optional<Contents> Audit(std::span<const unsigned> Required,
    std::span<const unsigned> A,std::span<const unsigned> B)
{
    auto Unique=[](std::span<const unsigned> Input){
        std::vector<unsigned> V(Input.begin(),Input.end());
        std::sort(V.begin(),V.end());
        V.erase(std::unique(V.begin(),V.end()),V.end());
        return V;
    };
    const auto R=Unique(Required),X=Unique(A),Y=Unique(B);
    if (R.empty() || R.size()!=Required.size()) return {};
    auto Absent=[](const auto& From,const auto& In){
        std::vector<unsigned> V;
        for (unsigned Id:From)
            if (!std::binary_search(In.begin(),In.end(),Id)) V.push_back(Id);
        return V;
    };
    return Contents{Absent(R,X),Absent(R,Y),Absent(X,R),Absent(Y,R),X==Y};
}

template<class Totals>
std::optional<Contents> AdultForms(const Totals& A,const Totals& B)
{
    constexpr unsigned Required[]={101,102,103,201,202,203,301,302};
    const auto Present=[](const Totals& T){
        std::vector<unsigned> V;
        unsigned Id=0;
        for (auto Count:T.Forms)
        {
            if (Count) V.push_back(Id);
            ++Id;
        }
        return V;
    };
    const auto X=Present(A),Y=Present(B);
    return Audit(Required,X,Y);
}
}
