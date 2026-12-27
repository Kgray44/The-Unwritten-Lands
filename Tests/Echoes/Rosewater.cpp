// Branch-only terrain recipe. No private art, roots, optical or runtime clearance.
#include "WildwoodStudio/StudioTerrain.h"
#include "Echoes/Interior.h"
#include <cassert>
#include <cstdio>
#include <map>

namespace E=Echoes;
using namespace WildwoodStudio;

static void Trial(std::uint64_t Seed)
{
    TerrainRecipe R;
    R.Seed=Seed; R.Version=RosewaterTerrainVersion;
    R.HalfExtentM=256.; R.CellM=4.; R.ReliefM=84.; R.MicroReliefM=.42; R.FineReliefM=.055;
    R.ContinuousDryValley=R.NaturalInletBanks=R.NaturalDryLandforms=true;
    TerrainField Field;
    assert(Field.Build(R));
    const auto L=Field.GetRosewaterLayout();
    const auto World=[&](double X,double Y){return Field.SampleMesh(X,Y,1.);};
    const auto Before=Rosewater::FindWalk(L,World);
    assert(Before.Found && Before.MeadowFound);
    std::map<std::pair<double,double>,E::Ground> Cache;
    auto Sample=[&](double X,double Y)
    {
        auto [It,New]=Cache.try_emplace({X,Y});
        if (New)
        {
            const auto P=L.World(X,Y);
            const auto Q=World(P.X,P.Y);
            const auto Near=[&](const auto& A){return std::hypot(P.X-A.X,P.Y-A.Y)<6.;};
            const bool Keep=Near(Before.Bank) || Near(Before.Grove) || Near(Before.Approach) ||
                            Near(Before.Meadow) || Near(L.IslandCrown) || Near(L.FallsFoot);
            It->second={Q.HeightM,Q.WaterSurfaceM,Q.Slope,Q.Valid,Q.Wet,Keep || (!Q.Wet && (Q.Channel || Q.Pond))};
        }
        return It->second;
    };
    std::vector<E::Reach> Candidates;
    // Candidate geometry only. Feed and tail are sample keys, not a native port.
    for (int Y=-145;Y<=195;Y+=2)
        if (Y<-65 || (Y>65 && (Y<96 || Y>115)))
        for (double Offset : {5.,5.25,5.5,5.75,6.})
            Candidates.push_back({Candidates.size()+1,Rosewater::CenterX(L,Y)-Offset,double(Y),60,61,true});
    auto Chosen=E::Select(E::Region::New,nullptr,E::Mill,3,Seed,Candidates,Sample);
    std::reverse(Candidates.begin(),Candidates.end());
    assert(E::Select(E::Region::New,nullptr,E::Mill,3,Seed,Candidates,Sample)==Chosen);
    std::printf("inlet/outlet candidates %zu, reach %llu. ",Candidates.size(),Chosen ? Chosen->ReachId : 0);
    Candidates.clear();
    // Disused lakeside race. No live supply may be inferred from still water.
    for (int Y=-35;Y<=35;++Y)
    {
        const double Edge=L.LakeX-L.RX*std::sqrt(1.-Y*Y/(L.RY*L.RY));
        for (double Offset : {1.5,2.,2.5,3.,3.5,4.,4.5})
            Candidates.push_back({1000+Candidates.size(),Edge-Offset,double(Y),60,61,true,5.8});
    }
    Chosen=E::Select(E::Region::New,nullptr,E::Mill,3,Seed,Candidates,Sample);
    std::reverse(Candidates.begin(),Candidates.end());
    assert(E::Select(E::Region::New,nullptr,E::Mill,3,Seed,Candidates,Sample)==Chosen);
    bool Linked=false;
    if (Chosen)
    {
        const auto Bank=L.Local(Before.Bank.X,Before.Bank.Y);
        const auto End=Bank.Y>Chosen->Floor.Y ? Chosen->Path.back() : Chosen->Path.front();
        const auto DX=End.X-Bank.X,DY=End.Y-Bank.Y;
        const double Distance=std::hypot(DX,DY);
        const auto Corner=[&](double D){return E::Point{Bank.X+DX*D/Distance,Bank.Y+DY*D/Distance,0.};};
        // Existing protected apron walked without additions or edits.
        bool Clear=true;
        for (int I=0;I<=17;++I)
        {
            const auto P=Corner(I*.4);
            const auto G=Sample(P.X,P.Y);
            Clear &= G.Valid && !G.Wet && G.Grade<=.35;
        }
        Linked=Clear && E::FromBend(*Chosen,Corner(6.8),Sample);
        std::printf("apron %d, paved connector %d, length %.2f m. ",int(Clear),int(Linked),Distance);
    }
    std::fflush(stdout);
    assert(Chosen && Linked);
    const auto Plan=E::Interior(*Chosen,{});
    assert(!Plan.Pieces.empty() && !Plan.Sleeve);
    const auto After=Rosewater::FindWalk(L,World);
    assert(After.Found && After.MeadowFound && Before.Bank.X==After.Bank.X &&
           Before.Bank.Y==After.Bank.Y && Before.WetReach.Z==After.WetReach.Z);
    for (const auto& [XY,G] : Cache)
    {
        const auto P=L.World(XY.first,XY.second);
        const auto Q=World(P.X,P.Y);
        assert(G.Z==Q.HeightM && G.Wet==Q.Wet && G.Stage==Q.WaterSurfaceM);
    }
    std::printf("Rosewater %llx: %zu samples, %zu candidate origins, existing bank stable, reach %llu\n",
                Seed,Cache.size(),Candidates.size(),Chosen ? Chosen->ReachId : 0);
    if (Chosen) std::printf("floor %.2f %.2f %.2f, cottage %.2f, water %.2f\n",
        Chosen->Floor.X,Chosen->Floor.Y,Chosen->Floor.Z,Chosen->Cottage.Z,Chosen->Wheel.Z-1.12);
}

int main()
{
    Trial(0x48414e414d493031ULL);
    Trial(0x48414e414d493032ULL);
}
