#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBiomePopulation.h"
#include <cassert>
#include <iostream>
namespace W=WildwoodStudio;
namespace A=W::ForestArt;
namespace B=W::BiomePopulation;
static W::BiomeRecipe::Recipe Recipe(bool Conifer)
{
    W::BiomeRecipe::Recipe R;R.Name=Conifer?"spruce-study":"pioneer-study";R.Size=1;
    auto& Region=R.Regions[0];Region.Name=R.Name;Region.Background=true;Region.Definition.RegionId=Conifer?7u:8u;
    Region.Definition.Normal=Verdant::Ecoregions::Defaults.Wildwood;
    for(auto& P:Region.Definition.Targets.Rows){P.Conifer=static_cast<std::uint8_t>(Conifer?100:0);P.Pioneer=static_cast<std::uint8_t>(Conifer?0:100);P.Hardwood=P.Wetwood=0;P.Density=90;P.Closure=90;P.Shrub=70;P.Grass=65;P.Moss=60;}
    return R;
}
int main()
{
    W::TerrainRecipe T;T.Seed=92461;T.HalfExtentM=256.;W::TerrainField Field;assert(Field.Build(T));
    const auto One=Recipe(true),Two=Recipe(false);B::Frozen F1,F2,Legacy;assert(F1.Begin(One,T)&&F2.Begin(Two,T)&&!F1.Begin(Two,T));
    assert(F1.Fingerprint()!=F2.Fingerprint()&&F1.Seed(T.Seed)!=F2.Seed(T.Seed)&&Legacy.Seed(T.Seed)==T.Seed);
    auto Reordered=One;Reordered.Regions[0].Definition.Targets.Rows[0].Density=1;B::Frozen F3;assert(F3.Begin(Reordered,T)&&F3.Fingerprint()!=F1.Fingerprint());
    unsigned Conifer=0,Pioneer=0,Dry=0,Water=0;
    for(int Ty=-3;Ty<=3;++Ty)for(int Tx=-3;Tx<=3;++Tx){
        const auto Physical=[&](double X,double Y){return Field.SampleMesh(X,Y,1.);};
        const auto S1=[&](double X,double Y){return F1.Sample(Field,X,Y,Physical(X,Y));};
        const auto S2=[&](double X,double Y){return F2.Sample(Field,X,Y,Physical(X,Y));};
        const auto C=Physical((Tx+.5)*A::TileM,(Ty+.5)*A::TileM);
        const auto Q=S1((Tx+.5)*A::TileM,(Ty+.5)*A::TileM);
        if(C.Valid&&!C.Wet&&!C.Channel&&C.WaterDepthM<=.001&&Q.Biome.Active){
            ++Dry;assert(Q.HeightM==C.HeightM&&Q.NormalX==C.NormalX&&Q.NormalY==C.NormalY&&Q.NormalZ==C.NormalZ&&Q.WaterDepthM==C.WaterDepthM);
        }
        const auto Plan1=A::PlanTile(F1.Seed(T.Seed),Tx,Ty,S1,A::NoExtraClearance{},nullptr,true,true,false,true);
        const auto Again=A::PlanTile(F1.Seed(T.Seed),Tx,Ty,S1,A::NoExtraClearance{},nullptr,true,true,false,true);
        assert(Plan1.Items==Again.Items);
        const auto Plan2=A::PlanTile(F2.Seed(T.Seed),Tx,Ty,S2,A::NoExtraClearance{},nullptr,true,true,false,true);
        for(const auto& V:Plan1.Items){const auto S=S1(V.X,V.Y);assert(S.Valid&&!S.Wet&&!S.Channel&&S.WaterDepthM<=.001);if(A::Mature(V.Kind)){assert(V.Kind==A::Role::Spruce);++Conifer;}}
        for(const auto& V:Plan2.Items){const auto S=S2(V.X,V.Y);assert(S.Valid&&!S.Wet&&!S.Channel&&S.WaterDepthM<=.001);if(A::Mature(V.Kind)){assert(V.Kind==A::Role::Aspen);++Pioneer;}}
        const auto L1=[&](double X,double Y){return A::FromTerrain(Physical(X,Y));};
        const auto L2=[&](double X,double Y){return Legacy.Sample(Field,X,Y,Physical(X,Y));};
        assert(A::PlanTile(T.Seed,Tx,Ty,L1).Items==A::PlanTile(Legacy.Seed(T.Seed),Tx,Ty,L2).Items);
    }
    for(int Y=-112;Y<=112;Y+=8)for(int X=-112;X<=112;X+=8){
        const auto P=Field.SampleMesh(X,Y,1.);if(!P.Valid||(!P.Wet&&!P.Channel&&P.WaterDepthM<=.025))continue;
        const auto Q=F1.Sample(Field,X,Y,P);assert(!Q.Biome.Active);++Water;
    }
    assert(Conifer>0&&Pioneer>0&&Dry>10&&Water>0);
    A::Site Site;Site.Valid=true;Site.Biome.Active=true;Site.Biome.Hardwood=.8;Site.Biome.Wetwood=.2;
    A::Placement Candidate;Candidate.Kind=A::Role::Spruce;assert(!A::BiomeAdmits(Site,Candidate));Candidate.Kind=A::Role::Aspen;assert(!A::BiomeAdmits(Site,Candidate));assert(B::Frozen::UnboundMatureShare(Site)==1.);
    Candidate.Kind=A::Role::Grass;assert(!A::BiomeAdmits(Site,Candidate));Site.Biome.Grass=1.;assert(A::BiomeAdmits(Site,Candidate));Site.Wet=true;assert(!A::BiomeAdmits(Site,Candidate));
    std::cout<<"Named biome physical population spruce="<<Conifer<<" aspen="<<Pioneer<<" dry="<<Dry<<" water="<<Water<<"; legacy plan equality and stable replay\n";
}
