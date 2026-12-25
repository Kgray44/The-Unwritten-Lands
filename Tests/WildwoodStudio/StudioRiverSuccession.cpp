#include "../../Source/UnwrittenLands/WildwoodStudio/StudioRiverSuccession.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include <cassert>
#include <cstdio>
namespace R=WildwoodStudio::RiverSuccession;
int main(){
 R::Context c;c.Valid=true;c.FlowKnown=true;c.Channel=true;c.Wet=true;c.Depth=.4;c.Drainage=.1;c.ChannelDistanceM=.2;c.FlowAreaM2=3000.;c.Slope=.25;c.WaterGrade=.04;c.Moisture=.8;c.Canopy=.6;
 assert(R::Classify(c)==R::Habitat::Headwater);c.WaterGrade=.10;assert(R::Classify(c)==R::Habitat::Rapids);assert(R::Opportunities(c,.9,0.).Tree==0.);
 c.Channel=false;c.Wet=false;c.Depth=0.;c.Drainage=2.;c.SignedBend=.60;c.SignedBank=1.1;assert(R::Classify(c)==R::Habitat::InsideBar);const auto inside=R::Opportunities(c,.9,0.);c.SignedBank=-1.1;assert(R::Classify(c)==R::Habitat::OutsideBank);const auto outside=R::Opportunities(c,.9,0.);assert(inside.Gravel>outside.Gravel&&inside.Boulder<outside.Boulder);
 c.FlowKnown=false;c.Drainage=20.;c.Moisture=.85;c.Canopy=.9;c.Exposure=.18;assert(R::Classify(c)==R::Habitat::None&&R::Opportunities(c,.9,0.).Stump>.3);c.Wet=true;assert(R::Opportunities(c,.9,0.).Stump==0.);
 R::NativeAdmission no;assert(!no.Ready(R::Family::CoarseRock,false));R::NativeAdmission readback{true,true,true,true,true,true,true,false,false};assert(readback.Ready(R::Family::Boulder,false)&&!readback.Ready(R::Family::Boulder,true)&&!readback.Ready(R::Family::RiparianTree,false)&&!readback.Ready(R::Family::GravelMaterial,false));
 std::vector<R::FloorPoint> skirt;for(int i=-2;i<=2;++i)for(int j=-2;j<=2;++j){const double x=double(i)*.2,y=double(j)*.2;skirt.push_back({x,y,.22*x-.10*y});}
 auto sample=[](double x,double y){WildwoodStudio::AdaptiveQuery q;q.Valid=true;q.HeightM=10.+.22*x-.10*y;return q;};
 auto fit=R::MatchStumpSkirt(skirt,0.,0.,0.,1.,sample);assert(fit.Valid&&fit.MaximumMismatch<.005);assert(!R::MatchStumpSkirt(skirt,0.,0.,1.57,1.,sample).Valid);
 WildwoodStudio::TerrainRecipe recipe;recipe.HalfExtentM=256.;recipe.CellM=4.;recipe.ReliefM=84.;recipe.FineReliefM=.055;
 WildwoodStudio::TerrainField field;assert(field.Build(recipe,true,true));WildwoodStudio::AdaptiveMesh mesh;WildwoodStudio::AdaptivePlan plan;assert(WildwoodStudio::BuildStudioAdaptive(field,mesh,plan));
 std::array<unsigned,11> counts{};unsigned flow=0,stump=0;
 for(int j=-248;j<=248;j+=4)for(int i=-248;i<=248;i+=4){auto actual=R::Read(field,mesh,double(i),double(j));assert(actual.Valid);const auto h=R::Classify(actual);++counts[unsigned(h)];if(actual.FlowKnown){++flow;assert(std::abs(std::hypot(actual.FlowX,actual.FlowY)-1.)<1e-8&&actual.ChannelNode<field.Nodes().size());}if(R::Opportunities(actual,.85,0.).Stump>.1)++stump;}
 assert(flow>0&&stump>0&&counts[unsigned(R::Habitat::None)]>0);std::printf("actual terrain derived habitat samples flow=%u stump=%u\n",flow,stump);for(unsigned i=0;i<counts.size();++i)std::printf("habitat=%u sites=%u (opportunity only, no native placements)\n",i,counts[i]);
}
