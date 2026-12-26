#pragma once
// Ecological placement contracts for distinct actual owned source families.
// Counts are prior registry metadata only: never turn count into an instance,
// hardcode an unverified runtime package, or replace existing stock.
#include <array>
#include <algorithm>
#include <cmath>
namespace WildwoodStudio::BotanicalSuccession {
enum class Family : unsigned { Bilberry,DryReeds,Lingonberry,Balsam,Nettle,ArroyoWillow,Heather,Elder,Rowan,Bulrush,SandVerbena,Knotweed,JapaneseCypress,UtahJuniper,Dandelion,Spindle,BlackAlder,BlackPoplar,DeadPine };
enum class Role : unsigned { BerryGround,SenescentReed,EvergreenLow,ShadeForb,DisturbedForb,RiparianShrub,Heath,ForestEdge,WoodlandCanopy,EmergentReed,SandShore,RestrictedRiparian,SignatureEvergreen,DrySpecialist,OpenFlower,WoodyMiddle,WetCanopy,FloodplainCanopy,StandingSnag };
enum class Region : unsigned { OrdinaryForest,Hanami,Heath,DrySpecialist,SandyShore,DisturbedWetland };
enum class MotionRole : unsigned { RootedDifferential,IndependentWood,AnchoredDeadwood };
struct Record {Family Id;Role Guild;unsigned PrimaryCount,ExternalAuditHeld,PristinePriority;MotionRole Motion;};
inline constexpr std::array<Record,19> Catalog={{
 {Family::Bilberry,Role::BerryGround,4,4,0,MotionRole::RootedDifferential},
 {Family::DryReeds,Role::SenescentReed,4,4,0,MotionRole::RootedDifferential},
 {Family::Lingonberry,Role::EvergreenLow,7,7,0,MotionRole::RootedDifferential},
 {Family::Balsam,Role::ShadeForb,5,5,0,MotionRole::RootedDifferential},
 {Family::Nettle,Role::DisturbedForb,6,6,0,MotionRole::RootedDifferential},
 {Family::ArroyoWillow,Role::RiparianShrub,4,4,0,MotionRole::IndependentWood},
 {Family::Heather,Role::Heath,6,6,0,MotionRole::RootedDifferential},
 {Family::Elder,Role::ForestEdge,4,4,0,MotionRole::IndependentWood},
 {Family::Rowan,Role::WoodlandCanopy,11,7,0,MotionRole::IndependentWood},
 {Family::Bulrush,Role::EmergentReed,6,6,0,MotionRole::RootedDifferential},
 {Family::SandVerbena,Role::SandShore,6,6,0,MotionRole::RootedDifferential},
 {Family::Knotweed,Role::RestrictedRiparian,7,7,0,MotionRole::RootedDifferential},
 {Family::JapaneseCypress,Role::SignatureEvergreen,7,7,0,MotionRole::IndependentWood},
 {Family::UtahJuniper,Role::DrySpecialist,4,4,0,MotionRole::IndependentWood},
 {Family::Dandelion,Role::OpenFlower,18,0,18,MotionRole::RootedDifferential},
 {Family::Spindle,Role::WoodyMiddle,4,0,4,MotionRole::IndependentWood},
 {Family::BlackAlder,Role::WetCanopy,4,0,4,MotionRole::IndependentWood},
 {Family::BlackPoplar,Role::FloodplainCanopy,4,0,4,MotionRole::IndependentWood},
 {Family::DeadPine,Role::StandingSnag,5,0,5,MotionRole::AnchoredDeadwood}
}};
struct Site {
 bool Valid=false,Channel=true,StandingWater=true,RouteReserved=true,ActualWetEdge=false;
 bool Acidic=false,Disturbed=false,Sandy=false,AutumnOrWinter=false,ExistingDeadwoodPocket=false;
 Region Biome=Region::OrdinaryForest;
 double Moisture=0.,GroundLight=0.,CanopyLight=0.,Slope=0.,Rock=0.,WaterDepth=0.,WetEdgeDistance=0.;
};
inline bool Unit(double x){return std::isfinite(x)&&x>=0.&&x<=1.;}
inline bool Base(const Site& s){return s.Valid&&!s.RouteReserved&&Unit(s.Moisture)&&Unit(s.GroundLight)&&Unit(s.CanopyLight)&&Unit(s.Rock)&&
 std::isfinite(s.Slope)&&s.Slope>=0.&&std::isfinite(s.WaterDepth)&&s.WaterDepth>=0.&&std::isfinite(s.WetEdgeDistance)&&s.WetEdgeDistance>=0.;}
inline bool Dry(const Site& s){return !s.Channel&&!s.StandingWater&&s.WaterDepth<=.001;}
inline bool Riparian(const Site& s,double reach){return Dry(s)&&s.ActualWetEdge&&s.WetEdgeDistance<=reach;}
inline double Habitat(const Record& r,const Site& s){
 if(!Base(s))return 0.;
 // Two rooted wet-edge forms are never permitted in hydraulic channels;
 // shallow inundation requires a separately actual wet topology/contact gate.
 if(r.Guild==Role::EmergentReed||r.Guild==Role::SenescentReed){
  if(s.Channel||!s.ActualWetEdge||s.WetEdgeDistance>2.||s.WaterDepth>.12||s.Moisture<.65||s.GroundLight<.35||s.Slope>.12||
     (r.Guild==Role::SenescentReed&&!s.AutumnOrWinter))return 0.;
  return s.Moisture*(.40+.60*s.GroundLight);
 }
 if(!Dry(s)||s.Rock>.58||s.Slope>.35)return 0.;
 switch(r.Guild){
 case Role::BerryGround:case Role::EvergreenLow:
  return s.Acidic&&s.Moisture>=.32&&s.Moisture<=.84&&s.GroundLight>=.16&&s.GroundLight<=.70?.45+.55*s.Moisture:0.;
 case Role::ShadeForb:return s.Moisture>=.46&&s.GroundLight>=.10&&s.GroundLight<=.66?s.Moisture:0.;
 case Role::DisturbedForb:return s.Disturbed&&s.Moisture>=.45&&s.GroundLight>=.28?s.Moisture*s.GroundLight:0.;
 case Role::RiparianShrub:return Riparian(s,12.)&&s.Moisture>=.55&&s.GroundLight>=.30?s.Moisture:0.;
 case Role::Heath:return s.Biome==Region::Heath&&s.Acidic&&s.GroundLight>=.52&&s.Moisture<=.62?s.GroundLight:0.;
 case Role::ForestEdge:case Role::WoodyMiddle:return s.Moisture>=.30&&s.GroundLight>=.22&&s.CanopyLight>=.30?s.GroundLight:0.;
 case Role::WoodlandCanopy:return s.Slope<=.20&&s.CanopyLight>=.42&&s.Moisture>=.30&&s.Moisture<=.82?s.CanopyLight:0.;
 case Role::SandShore:return s.Biome==Region::SandyShore&&s.Sandy&&s.GroundLight>=.62&&s.Moisture<=.45?s.GroundLight:0.;
 case Role::RestrictedRiparian:return s.Biome==Region::DisturbedWetland&&s.Disturbed&&Riparian(s,8.)&&s.Moisture>=.65?s.Moisture:0.;
 case Role::SignatureEvergreen:return s.Biome==Region::Hanami&&s.Slope<=.22&&s.Moisture>=.32&&s.Moisture<=.81&&s.CanopyLight>=.35?s.Moisture:0.;
 case Role::DrySpecialist:return s.Biome==Region::DrySpecialist&&s.Moisture<=.34&&s.CanopyLight>=.55?s.CanopyLight:0.;
 case Role::OpenFlower:return s.GroundLight>=.55&&s.Moisture>=.22&&s.Moisture<=.72?s.GroundLight:0.;
 case Role::WetCanopy:return Riparian(s,16.)&&s.Moisture>=.54&&s.CanopyLight>=.38?s.Moisture:0.;
 case Role::FloodplainCanopy:return Riparian(s,24.)&&s.Slope<=.18&&s.Moisture>=.50&&s.CanopyLight>=.55?s.CanopyLight:0.;
 case Role::StandingSnag:return s.ExistingDeadwoodPocket&&s.Slope<=.24?.65:0.;
 default:return 0.;
 }
}
struct Qualification {
 bool ExactSource=false,FreshRuntimeGraph=false,ActualAssembledGeometry=false,SourceSupport=false,NativeMotionRole=false;
 bool NativeDryOrWetSupport=false,ActualColliderOrNoCollision=false,ActualWorldContact=false,PrivateApproved=false;
 bool WetTopologyPreserved=false;
};
inline bool Qualified(const Record& r,const Site& s,const Qualification& q){
 if(Habitat(r,s)<=0.||!q.ExactSource||!q.FreshRuntimeGraph||!q.ActualAssembledGeometry||!q.SourceSupport||!q.NativeMotionRole||
  !q.NativeDryOrWetSupport||!q.ActualColliderOrNoCollision||!q.ActualWorldContact||!q.PrivateApproved)return false;
 return Dry(s)||q.WetTopologyPreserved;
}
// Ground categories are deliberately separate from botanical stock. Authentic
// existing qualified dry gravel is a thin visual shell only; no hydraulic
// proxy, rock ledge or collision. Living grass/forb requires rooted motion;
// petal/debris requires real terrain support. Different source admissions never
// imply coverage or use an unmeasured visual percentage.
enum class GroundRole : unsigned { DryGravelShell,GrassAccent,LowBroadleaf,PetalLitter,CliffFormation,MossyStump };
struct GroundPolicy {GroundRole Role;unsigned PriorSourceForms;bool NativeFixtureOnly;};
inline constexpr std::array<GroundPolicy,6> Ground={{
 {GroundRole::DryGravelShell,3,true},{GroundRole::GrassAccent,2,true},{GroundRole::LowBroadleaf,2,true},
 {GroundRole::PetalLitter,3,true},{GroundRole::CliffFormation,0,true},{GroundRole::MossyStump,0,true}
}};
inline bool GroundHabitat(GroundRole r,const Site& s,bool geology,bool petalSourceCanopy){
 if(!Base(s)||!Dry(s))return false;
 switch(r){
 case GroundRole::DryGravelShell:return geology&&s.Rock>=.18&&s.Slope<=.28;
 case GroundRole::GrassAccent:return s.GroundLight>=.48&&s.Moisture>=.20&&s.Moisture<=.75&&s.Rock<=.45;
 case GroundRole::LowBroadleaf:return s.GroundLight>=.18&&s.GroundLight<=.72&&s.Moisture>=.30&&s.Rock<=.45;
 case GroundRole::PetalLitter:return s.Biome==Region::Hanami&&petalSourceCanopy&&s.Slope<=.28;
 case GroundRole::CliffFormation:return false; // no actual source contour/collider proof yet
 case GroundRole::MossyStump:return false; // no calibrated source skirt proof yet
 }
 return false;
}
}
