#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace Verdant::Aesthetica
{
// Presentation only. The stand owns the original acceptance tests, transforms,
// cap, masks and asset checks. Collect indices AFTER a successful Emplace.
class FCoveScarps
{
    using FIndices = std::array<int,4>;
    FIndices Slots{-1,-1,-1,-1};
    bool Invalid=false;

public:
    template<class World>
    static bool Eligible(int Version, const World* W)
    {
        return Version==8 && W && W->Field.Seed==1166u && W->Producer==0x54530103u &&
               W->Digest==0x13780f7cu;
    }

    template<class Parting>
    void Accepted(int Index, int X, int Y, double U, double V, double Z, const Parting& B)
    {
        if (X<26 || X>29 || Y<4 || Y>5) return;
        struct Site { int I,J; double X,Y,Z,A,B,W,H; };
        constexpr Site Sites[]={
            {26,5, 93.578113,18.331733,9.019354,-.168075,1.494425, .955942,1.256405},
            {28,5,102.821486,18.753836,8.749334,-.220000,1.645000,1.002711,1.186616},
            {29,5,106.179635,19.782136,9.722794,-.217500,1.598459, .951208, .787651},
            {29,4,106.151990,16.726932,4.838384,-.147500,1.645000,1.092222, .781331}
        };
        for (int K=0; K<4; ++K)
        {
            const auto& S=Sites[K];
            if (X!=S.I || Y!=S.J) continue;
            const auto Near=[](double A,double Ref){return std::abs(A-Ref)<.00002;};
            if (Index<0 || Slots[K]!=-1 || !Near(U,S.X) || !Near(V,S.Y) || !Near(Z,S.Z) ||
                !Near(B.RiseX,S.A) || !Near(B.RiseY,S.B) || !Near(B.Width,S.W) || !Near(B.Height,S.H))
                Invalid=true;
            Slots[K]=Index;
        }
    }

    // Recheck the support lattice in metres at final submission. A changed
    // floor or a missing/duplicated acceptance leaves the whole batch stock.
    template<class World,class Ground>
    std::optional<FIndices> Resolve(int Version, const World* W, int Count, const Ground& Bed) const
    {
        if (Invalid || !Eligible(Version,W) || Count<4 || Count>1200) return {};
        FIndices Result=Slots;
        std::sort(Result.begin(),Result.end());
        if (Result.front()<0 || Result.back()>=Count ||
            std::adjacent_find(Result.begin(),Result.end())!=Result.end()) return {};
        constexpr int Cm[]={570,513,455,396,337, 1178,1105,1142,1054,967, 1757,1652};
        for (int K=0; K<12; ++K)
        {
            const int X=K<10 ? 92+4*(K%5) : 104+4*(K-10);
            const int Y=16+4*(K/5);
            if (!(std::abs(Bed(X,Y)-Cm[K]*.01)<.0001)) return {};
        }
        return Result;
    }
};
}
