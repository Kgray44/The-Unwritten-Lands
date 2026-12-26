#include "../../Source/UnwrittenLands/WildwoodStudio/BotanicalSuccessionRoles.h"
#include <cassert>
#include <cstdio>
namespace B=WildwoodStudio::BotanicalSuccession;
int main(){
 unsigned external=0,pristine=0;
 B::Site s;s.Valid=true;s.Channel=false;s.StandingWater=false;s.RouteReserved=false;s.Moisture=.63;s.GroundLight=.55;s.CanopyLight=.55;s.Slope=.08;s.Rock=.24;s.WetEdgeDistance=1.;s.ActualWetEdge=true;s.Acidic=true;
 B::Qualification q;
 for(const auto& r:B::Catalog){external+=r.ExternalAuditHeld;pristine+=r.PristinePriority;assert(!B::Qualified(r,s,q));}
 assert(external==77&&pristine==35);
 const auto find=[](B::Family f)->const B::Record&{for(const auto& r:B::Catalog)if(r.Id==f)return r;assert(false);return B::Catalog[0];};
 assert(B::Habitat(find(B::Family::JapaneseCypress),s)==0.);auto hanami=s;hanami.Biome=B::Region::Hanami;
 assert(B::Habitat(find(B::Family::JapaneseCypress),hanami)>0.);
 assert(B::Habitat(find(B::Family::UtahJuniper),hanami)==0.);
 // The ordinary moist fixture (.63) is below the reed-specific .65 gate.
 auto insufficientWet=s;insufficientWet.StandingWater=true;insufficientWet.WaterDepth=.08;
 assert(B::Habitat(find(B::Family::Bulrush),insufficientWet)==0.);
 auto wet=insufficientWet;wet.Moisture=.70;
 auto dampBank=wet;dampBank.StandingWater=false;dampBank.WaterDepth=0.;
 assert(B::Habitat(find(B::Family::Bulrush),dampBank)>0.&&B::Habitat(find(B::Family::Dandelion),dampBank)>0.);
 auto deep=wet;deep.WaterDepth=.13;assert(B::Habitat(find(B::Family::Bulrush),deep)==0.);
 auto notEdge=wet;notEdge.ActualWetEdge=false;assert(B::Habitat(find(B::Family::Bulrush),notEdge)==0.);
 assert(B::Habitat(find(B::Family::Bulrush),wet)>0.&&B::Habitat(find(B::Family::Dandelion),wet)==0.);
 assert(B::Habitat(find(B::Family::DryReeds),wet)==0.);wet.AutumnOrWinter=true;assert(B::Habitat(find(B::Family::DryReeds),wet)>0.);
 q.ExactSource=q.FreshRuntimeGraph=q.ActualAssembledGeometry=q.SourceSupport=q.NativeMotionRole=true;
 q.NativeDryOrWetSupport=q.ActualColliderOrNoCollision=q.ActualWorldContact=q.PrivateApproved=true;
 assert(!B::Qualified(find(B::Family::Bulrush),wet,q));q.WetTopologyPreserved=true;assert(B::Qualified(find(B::Family::Bulrush),wet,q));
 wet.Channel=true;assert(!B::Qualified(find(B::Family::Bulrush),wet,q));
 assert(B::GroundHabitat(B::GroundRole::DryGravelShell,s,true,false));
 assert(!B::GroundHabitat(B::GroundRole::DryGravelShell,wet,true,false));
 assert(B::GroundHabitat(B::GroundRole::PetalLitter,hanami,true,true));
 assert(!B::GroundHabitat(B::GroundRole::PetalLitter,hanami,true,false));
 assert(!B::GroundHabitat(B::GroundRole::CliffFormation,s,true,false)&&!B::GroundHabitat(B::GroundRole::MossyStump,s,true,false));
 std::printf("19 source-role families: 77 external hard-graph holds, 35 pristine priorities; distinct ground gates; synthetic only\n");
}
