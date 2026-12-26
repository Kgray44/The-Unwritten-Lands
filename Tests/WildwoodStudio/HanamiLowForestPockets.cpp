#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include <cassert>
#include <cstdio>
namespace A=WildwoodStudio::ForestArt;
int main(){
 A::CrownMetrics M;M.CC0Production=true;M.HanamiLowForestApron=true;
 M.Scans[unsigned(A::Role::Yoshino)][0]={13.67588135,13.84561401,8.462453};
 // Actual current cbd4 CC0 source dimensions; synthetic budget cost tests
 // arithmetic only, not the unread native mesh triangle count.
 const A::ScanDimensions Fringe[]={{.1358651,.1086000,.1950490},{.1427976,.1664203,.2077025},{.1561509,.1685699,.2804490},{.2178481,.1869202,.2733581}};
 const A::ScanDimensions Herb[]={{.0772866,.0890633,.1314908},{.0654827,.0661648,.1045751},{.0641926,.043458,.062566},{.0597258,.0385091,.0217219},{.1035913,.0900575,.2167749},{.0823234,.0946834,.1927282}};
 const unsigned FC[]={3726,6589,6177,10835},HC[]={5896,5664,3592,1088,6984,8080};
 for(unsigned I=0;I<4;++I){M.Scans[unsigned(A::Role::ShrubFringe)][I]=Fringe[I];M.LowForestApronLod0[0][I]=FC[I];}
 for(unsigned I=0;I<6;++I){M.Scans[unsigned(A::Role::Nettle)][I]=Herb[I];M.LowForestApronLod0[1][I]=HC[I];}
 A::Placement C;C.Id=21;C.AssemblyId=22;C.Kind=A::Role::Yoshino;C.X=8.;C.Y=8.;C.Scale=1.;C.HeelRadiusM=.35;C.Interaction=A::Contact::Trunk;
 const std::vector<A::Placement> Crowns{C},Empty;
 const auto Dry=[](double,double){A::Site H;H.Valid=true;H.Moisture=.57;H.CanopyPotential=.70;H.RockPotential=.08;H.DrainageDistanceM=10.;H.Biome.Active=true;H.Biome.HanamiFloor=.65;return H;};
 const auto Wet=[&](double X,double Y){auto H=Dry(X,Y);H.Wet=true;return H;};
 A::TilePlan Base;A::Placement Existing;Existing.Id=10;Existing.X=3.;Existing.Y=3.;Existing.Kind=A::Role::Stone;Existing.Interaction=A::Contact::Obstacle;Existing.HeelRadiusM=.40;Base.Items.push_back(Existing);
 A::TilePlan P=Base,Repeat=Base,NoParent=Base,Water=Base,Off=Base;const auto Clear=[](const A::Placement&){return true;};
 M.HanamiForestFloorPockets=true; A::AppendHanamiLowForestAprons(P,UINT64_C(0x48414e414d493031),Dry,Clear,M,Crowns,Empty);
 A::AppendHanamiLowForestAprons(Repeat,UINT64_C(0x48414e414d493031),Dry,Clear,M,Crowns,Empty);
 A::AppendHanamiLowForestAprons(NoParent,1,Dry,Clear,M,Empty,Empty);A::AppendHanamiLowForestAprons(Water,1,Wet,Clear,M,Crowns,Empty);
 M.HanamiLowForestApron=false;A::AppendHanamiLowForestAprons(Off,1,Dry,Clear,M,Crowns,Empty);
 assert(P.Items.front()==Existing&&P.Items==Repeat.Items&&P.LowForestApronIds==Repeat.LowForestApronIds&&!P.LowForestApronIds.empty()&&P.Items.size()<=A::TileBudget&&P.LowForestApronTriangles<=A::LowForestApronTriangleCap);
 assert(NoParent.Items==Base.Items&&Water.Items==Base.Items&&Off.Items==Base.Items);
 unsigned F=0,N=0;for(std::size_t I=1;I<P.Items.size();++I){const auto& Q=P.Items[I];assert(Q.ParentId==C.Id&&Q.Scale==1.&&Q.Interaction==A::Contact::Rooted&&A::Owns(Q,0,0));F+=Q.Kind==A::Role::ShrubFringe;N+=Q.Kind==A::Role::Nettle;}assert(F+N==P.LowForestApronIds.size());
 assert(P.LowForestApronPocketIds==Repeat.LowForestApronPocketIds&&P.LowForestApronPocketIds.size()==P.LowForestApronIds.size());
 unsigned Largest=0;for(auto J:P.LowForestApronPocketIds)Largest=std::max(Largest,unsigned(std::count(P.LowForestApronPocketIds.begin(),P.LowForestApronPocketIds.end(),J)));assert(Largest>=3);
 std::printf("LOW_FOREST_POCKETS eligible=%u actual_plan=%zu fringe=%u herb=%u actual_source_costs=1 synthetic_habitat=1 native=0 optical=0\n",P.LowForestApronEligible,P.LowForestApronIds.size(),F,N);
}
