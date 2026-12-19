// Standalone C++20. Exercise actual ordinary 4 m producers, no UE runtime.
#include "Verdant/Ecoregions/Community.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace E=Verdant::Ecoregions;
namespace V=Terra::Valley;
namespace J=Verdant::CoveSelection;
using E::Family;
#define CHECK(expr) do { if (!(expr)) { std::printf("FAIL line %d %s\n",__LINE__,#expr); std::exit(1); } } while(false)

static void CheckRange(const E::Community& C)
{
    double Sum=0.;
    for (float Weight:C.Weights)
    {
        CHECK(Weight>=0 && Weight<=1);
        Sum+=Weight;
    }
    CHECK(std::abs(Sum-1.)<1.e-6);
    CHECK(std::abs(C.Conifer+C.Hardwood+C.Pioneer+C.Wetwood-1.)<1.e-6);
    CHECK(std::isfinite(C.TemperatureC));
    for (float F:{C.Rainfall,C.Humidity,C.Moisture,C.Exposure,C.Solar,C.Salt,C.Flood,
        C.Conifer,C.Hardwood,C.Pioneer,C.Wetwood,C.Age,C.Disturbance,C.Density,C.Closure,
        C.Canopy,C.Shrub,C.Grass,C.TuftHeight,C.Litter,C.Moss,C.Deadwood,C.Fungi,
        C.Shelter,C.Insects,C.Rustle,C.Creak,C.Crunch,C.Mud}) CHECK(F>=0 && F<=1);
}

static void RejectInvalid(V::World& W)
{
    const double Bad=std::numeric_limits<double>::quiet_NaN();
    CHECK(!E::Sample(W,Bad,0.) && !E::Sample(W,0.,513.) && !E::Sample(W,-513.,0.));
    CHECK(!E::Sample(W,0.,0.,Bad) && !E::Sample(W,0.,0.,1.01) && !E::Sample(W,0.,0.,-.1));
    auto Site=W.At(0.,0.);
    CHECK(Site && E::Sample(W,0.,0.,*Site));
    Site->Soil=Bad;
    CHECK(!E::Sample(W,0.,0.,*Site));
    const auto Producer=W.Producer;
    W.Producer=0;
    CHECK(!E::Sample(W,0.,0.));
    W.Producer=Producer;
    const auto Digest=W.Digest;
    W.Digest=Digest==J::Ridge.Digest ? J::Wildwood.Digest : J::Ridge.Digest;
    CHECK(!E::Sample(W,0.,0.));
    W.Digest=Digest;
    E::Profiles P;
    P[Family::Mixed].Age=101;
    CHECK(!E::Sample(W,0.,0.,std::nullopt,P));
    P=E::Defaults;
    P[Family::Marsh].Wetwood=0;
    CHECK(!E::Sample(W,0.,0.,std::nullopt,P));
    P=E::Defaults;
    for (auto& Row:P.Rows) Row.Closure=0;
    const auto Open=E::Sample(W,0.,0.,std::nullopt,P);
    CHECK(Open && Open->Closure==0 && Open->Weights==E::Sample(W,0.,0.)->Weights);
}

static int Seams(const V::World& W)
{
    // Both sides of tile borders and internal triangle diagonals.
    int Count=0;
    for (int X=-448;X<=448;X+=32)
    for (int Y=-448;Y<=448;Y+=16)
    for (double Offset:{0.,2.})
    {
        const auto A=E::Sample(W,X+Offset-1.e-6,Y+2.);
        const auto B=E::Sample(W,X+Offset+1.e-6,Y+2.);
        if (!A || !B) continue;
        for (unsigned I=0;I<E::FamilyCount;++I) CHECK(std::abs(A->Weights[I]-B->Weights[I])<1.e-4);
        CHECK(std::abs(A->Moisture-B->Moisture)<1.e-4 && std::abs(A->Exposure-B->Exposure)<1.e-4);
        ++Count;
    }
    CHECK(Count>250);
    return Count;
}

int main()
{
    std::array<int,E::FamilyCount> All{};
    std::vector<std::optional<E::Community>> Original(V::Count);
    int Shared=0,Different=0;
    for (auto Entry:{J::Wildwood,J::Corrie,J::Ridge})
    {
        auto W=J::ForestFor({Entry.Seed,512.,84.},Entry.Digest);
        CHECK(W.Valid() && W.Digest==Entry.Digest);
        RejectInvalid(W);
        const auto Nodes=W.Nodes;
        std::array<int,E::FamilyCount> Dominant{};
        int Land=0,Blends=0,Measured=0;
        double Age=0.,Damage=0.,Temp=0.,Conifer=0.,Wet=0.;
        for (int K=0;K<V::Count;++K)
        {
            const double X=V::X(K),Y=V::Y(K);
            const auto S=W.At(X,Y);
            CHECK(S);
            const auto C=E::Sample(W,X,Y,*S);
            CHECK(bool(C)==(S->ElevationM>0.));
            if (!C) continue;
            ++Land;
            CheckRange(*C);
            const auto& A=C->Weights;
            const auto Best=std::max_element(A.begin(),A.end());
            ++Dominant[Best-A.begin()];
            if (*Best<.8) ++Blends;
            Age+=C->Age; Damage+=C->Disturbance; Temp+=C->TemperatureC;
            Conifer+=C->Conifer; Wet+=C->Moisture;
            CHECK(!C->HasMeasuredCanopy && C->Canopy==C->Closure);
            if (Entry.Digest==J::Wildwood.Digest) Original[K]=C;
            if (Entry.Digest==J::Ridge.Digest && Original[K])
            {
                ++Shared;
                double Distance=0.;
                for (unsigned I=0;I<E::FamilyCount;++I) Distance+=std::abs(A[I]-Original[K]->Weights[I]);
                if (Distance>.5) ++Different;
            }
            if (K%43==0)
            {
                const auto Light=E::Sample(W,X,Y,0.);
                const auto Dark=E::Sample(W,X,Y,1.);
                CHECK(Light && Dark && Light->HasMeasuredCanopy && Dark->HasMeasuredCanopy);
                CheckRange(*Light); CheckRange(*Dark);
                CHECK(Light->Canopy==0 && Dark->Canopy==1 && Dark->Weights==A && Light->Weights==A);
                CHECK(Dark->Density==Light->Density && Dark->Closure==C->Closure && Dark->Age==C->Age);
                CHECK(Dark->Moisture>=Light->Moisture && Dark->Grass<=Light->Grass && Dark->Moss>=Light->Moss);
                ++Measured;
            }
        }
        // Same coordinates, different scheduling and fractional positions.
        for (int K=V::Count-1;K>=0;K-=7)
        {
            const double X=V::X(K)-.38,Y=V::Y(K)+1.14;
            const auto S=W.At(X,Y);
            if (S) CHECK(E::Sample(W,X,Y)==E::Sample(W,X,Y,*S));
            if (Entry.Digest==J::Wildwood.Digest) CHECK(E::Sample(W,V::X(K),V::Y(K))==Original[K]);
        }
        int Richness=0;
        std::printf("%08x land %d mixed<.8 %d seams %d canopy pairs %d mean C %.2f age %.3f storm %.3f conifer %.3f wet %.3f\n",
            W.Digest,Land,Blends,Seams(W),Measured,Temp/Land,Age/Land,Damage/Land,Conifer/Land,Wet/Land);
        for (unsigned I=0;I<E::FamilyCount;++I)
        {
            std::printf("%d ",Dominant[I]);
            All[I]+=Dominant[I];
            if (Dominant[I]>0) ++Richness;
        }
        std::puts("");
        CHECK(Richness>=10 && Blends>Land/4 && W.Nodes==Nodes);
    }
    std::printf("shared %d L1>.5 %d community %zu bytes\n",Shared,Different,sizeof(E::Community));
    CHECK(Shared>1000 && Different>Shared/3);
    for (int N:All) CHECK(N>0);
    std::puts("PASS");
}
