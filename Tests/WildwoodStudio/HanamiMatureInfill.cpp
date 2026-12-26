#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include <cassert>
#include <cstdio>
namespace W=WildwoodStudio;namespace A=W::ForestArt;namespace F=W::HanamiMatureInfill;
static A::CrownMetrics Metrics(){A::CrownMetrics M{{10.050,10.137,7.001},{5.304,3.927,2.764}};M.SpatialLayers=true;M.GeologicalLayers=true;M.CC0Production=true;M.HanamiSpringHabitatV8=true;M.Scans[0][0]={10.022,10.078,28.845};M.Scans[0][1]={10.583,9.710,23.170};M.Scans[0][2]={7.118,6.886,18.087};M.Scans[1][0]={5.430,5.181,14.632};M.Scans[1][1]={3.996,3.858,10.868};M.Scans[1][2]={2.816,2.712,7.682};return M;}
int main(){
 auto sample=[](double X,double Y){A::Site h;h.Valid=true;h.NormalZ=1.;h.Moisture=.59;h.Exposure=.28;h.CanopyPotential=.76;h.FernPotential=.8;h.RockPotential=.1;h.DrainageDistanceM=6.;h.Biome.Active=true;h.Biome.Conifer=.45;h.Biome.Pioneer=.38;h.Biome.Density=.62;h.Biome.Closure=.76;h.Biome.Age=.7;h.Biome.Shrub=.7;h.Biome.Grass=.3;h.Biome.Fern=.8;if(X>80.||Y>80.)h.Wet=true;return h;};
 auto H=sample(0.,0.);auto G=F::Respond(H,.7);assert(G.Conifer>0.&&G.Pioneer>0.&&G.Chance>0.);H.Biome.Conifer=H.Biome.Pioneer=0.;H.Biome.Hardwood=H.Biome.Wetwood=.5;assert(F::Respond(H,.7).Chance==0.);H=sample(0.,0.);H.Biome.SignatureGroveIntent=.8;assert(F::Respond(H,.7).Chance==0.);
 const auto Clear=[](const A::Placement& P){return P.X*P.X+P.Y*P.Y>9.;};auto M=Metrics();auto C=M;C.HanamiMatureInfill=true;std::vector<A::Placement> Extra;unsigned Baseline=0;
 for(int Y=-2;Y<=2;++Y)for(int X=-2;X<=2;++X){const auto B=A::PlanTile(92461,X,Y,sample,Clear,&M,false,true,true,true);const auto T=A::PlanTile(92461,X,Y,sample,Clear,&C,false,true,true,true);const auto N=A::PlanTile(92461,X,Y,sample,Clear,&M,true,true,false,true);const auto N2=A::PlanTile(92461,X,Y,sample,Clear,&C,true,true,false,true);
  assert(T.Items.size()==B.Items.size()+T.MatureInfillAccepted&&T.MatureInfillAccepted<=F::TileCap&&N.Items==N2.Items);for(const auto& P:B.Items){assert(std::find(T.Items.begin(),T.Items.end(),P)!=T.Items.end());Baseline+=A::Mature(P.Kind);}
  for(const auto& P:T.Items)if(P.MatureInfill){assert(A::Owns(P,X,Y)&&P.Scale==1.&&P.Interaction==A::Contact::Trunk&&(P.Kind==A::Role::Spruce||P.Kind==A::Role::Aspen));for(const auto& Q:N.Items)if(Q.Interaction==A::Contact::Trunk||Q.Interaction==A::Contact::Obstacle)assert(!A::PhysicalConflict(P,Q));Extra.push_back(P);}
 }
 assert(!Extra.empty());for(const auto& P:Extra)for(const auto& Q:Extra)if(P.Id!=Q.Id)assert(!A::PhysicalConflict(P,Q));
 std::printf("MATURE_INFILL synthetic original mature=%u extra=%zu exact old near IDs retained native=0\n",Baseline,Extra.size());
}
