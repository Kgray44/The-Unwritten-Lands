#pragma once
// Isolated future habitat contract. All gates default false; no runtime owner,
// package, world ID, scale, or source substitution is introduced here.
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace WildwoodStudio::BotanicalFamily {
enum class Family : unsigned { Bracken,Hazel,Oak,Willow,Ginkgo };
enum class Guild : unsigned { SingleFrond,LowWoody,Midstory,Canopy,RiparianWoody };
enum class Motion : unsigned { None,LeafContextOnly,ProgressiveFrond,IndependentWood,VisibleArticulatedFrond };
struct Form {Family Kind;unsigned Variant;Guild Role;unsigned BoneCount;double RefWidth,RefDepth,RefHeight;};
// Actual original native metadata REFERENCE bounds (m), not assembled native
// geometry or clearance. A future renderer/physical certificate supplies those.
inline constexpr std::array<Form,17> Forms={{
 {Family::Bracken,0,Guild::SingleFrond,15,.065,.541,1.016},
 {Family::Bracken,1,Guild::SingleFrond,15,.026,.411,.948},
 {Family::Bracken,2,Guild::SingleFrond,12,.303,.363,.703},
 {Family::Bracken,3,Guild::SingleFrond,12,.006,.405,.442},
 {Family::Hazel,0,Guild::Midstory,2355,5.014,4.573,4.745},
 {Family::Hazel,1,Guild::Midstory,1219,1.937,1.913,2.915},
 {Family::Hazel,2,Guild::LowWoody,176,1.417,1.179,1.741},
 {Family::Hazel,3,Guild::LowWoody,109,.685,.485,.887},
 {Family::Oak,3,Guild::Canopy,492,2.237,2.357,8.037},
 {Family::Willow,0,Guild::RiparianWoody,2601,7.650,6.463,8.624},
 {Family::Willow,1,Guild::RiparianWoody,1723,5.375,5.026,6.721},
 {Family::Willow,2,Guild::RiparianWoody,1993,3.676,3.499,4.553},
 {Family::Willow,3,Guild::RiparianWoody,1393,2.598,3.057,2.316},
 {Family::Ginkgo,0,Guild::Canopy,792,7.036,7.064,12.879},
 {Family::Ginkgo,1,Guild::Canopy,580,6.381,7.334,11.457},
 {Family::Ginkgo,2,Guild::Midstory,415,3.875,4.513,7.179},
 {Family::Ginkgo,3,Guild::Midstory,299,2.217,2.074,5.651}
}};
struct Certificate {
 Family Kind=Family::Bracken;unsigned Variant=0,Bones=0;
 bool ExactSource=false,FreshGraph=false,ActualProvider=false,ActualAssembledBounds=false;
 bool RootSourceEnvelope=false,ActualTestFloor=false,ActualWorldSeat=false,ActualIndependentContact=false;
 bool CollisionAgreesWithWood=false,NoCollisionNoNav=false,PrivateReviewed=false;
 Motion VisibleMotion=Motion::None;
 double NativeWidth=0.,NativeDepth=0.,NativeHeight=0.,RootReserve=0.;
};
struct Site {
 bool Valid=false,Wet=true,Channel=true,ReservedRoute=true;
 double WaterDepth=0.,Slope=0.,Moisture=0.,Exposure=0.,GroundLight=0.,CanopyLight=0.,Rock=0.,DrainageDistance=0.;
};
inline bool Unit(double x){return std::isfinite(x)&&x>=0.&&x<=1.;}
inline bool SiteValid(const Site& s){
 return s.Valid&&!s.Wet&&!s.Channel&&!s.ReservedRoute&&std::isfinite(s.WaterDepth)&&s.WaterDepth>=0.&&s.WaterDepth<=.001&&
    std::isfinite(s.Slope)&&s.Slope>=0.&&Unit(s.Moisture)&&Unit(s.Exposure)&&Unit(s.GroundLight)&&Unit(s.CanopyLight)&&Unit(s.Rock)&&
    std::isfinite(s.DrainageDistance)&&s.DrainageDistance>=0.;
}
inline const Form* Find(Family f,unsigned v){for(const auto& x:Forms)if(x.Kind==f&&x.Variant==v)return &x;return nullptr;}
inline bool SourceIdentityQualified(const Form& f,const Certificate& c){
 if(c.Kind!=f.Kind||c.Variant!=f.Variant||c.Bones!=f.BoneCount||!c.ExactSource||!c.FreshGraph||!c.ActualProvider||
    !c.ActualAssembledBounds||!c.RootSourceEnvelope||!c.ActualTestFloor||!c.PrivateReviewed)return false;
 if(!std::isfinite(c.NativeWidth)||!std::isfinite(c.NativeDepth)||!std::isfinite(c.NativeHeight)||!std::isfinite(c.RootReserve)||
    c.NativeWidth<=0.||c.NativeDepth<=0.||c.NativeHeight<=0.||c.RootReserve<=0.)return false;
 return true;
}
inline bool SourceQualified(const Form& f,const Certificate& c){
 if(!SourceIdentityQualified(f,c))return false;
 // Leaf-context-only optical motion is not woody branch geometry proof.
 if(f.Role==Guild::SingleFrond)return c.VisibleMotion==Motion::ProgressiveFrond&&c.NoCollisionNoNav;
 return c.VisibleMotion==Motion::IndependentWood&&c.CollisionAgreesWithWood;
}
inline bool ActualWorldQualified(const Form& f,const Certificate& c){
 return SourceQualified(f,c)&&c.ActualWorldSeat&&c.ActualIndependentContact;
}
// Tunable art envelopes, not statistical species occurrence fits. Each guild
// uses its own actual ground/canopy light and moisture/slope/rock conditions.
inline double Habitat(const Form& f,const Site& s){
 if(!SiteValid(s))return 0.;
 switch(f.Kind){
 case Family::Bracken:
  if(s.Slope>.40||s.Moisture<.26||s.Moisture>.86||s.Rock>.52||s.GroundLight<.10||s.GroundLight>.82)return 0.;
  return (.42+.58*s.Moisture)*(.55+.45*(1.-s.Exposure))*(1.-.50*std::abs(s.GroundLight-.42));
 case Family::Hazel:
  if(s.Slope>.32||s.Moisture<.30||s.Moisture>.88||s.Rock>.48||s.GroundLight<.14||s.CanopyLight<.20)return 0.;
  return (.30+.70*s.Moisture)*(.40+.60*s.GroundLight)*(1.-.35*s.Exposure);
 case Family::Oak:
  if(s.Slope>.20||s.Moisture<.23||s.Moisture>.78||s.Rock>.43||s.CanopyLight<.44||s.GroundLight<.24)return 0.;
  return (.30+.70*s.CanopyLight)*(1.-.45*std::abs(s.Moisture-.52));
 case Family::Willow:
  if(s.Slope>.18||s.Moisture<.54||s.Rock>.48||s.DrainageDistance>18.||s.CanopyLight<.36||s.GroundLight<.22)return 0.;
  return (.45+.55*s.Moisture)*(.45+.55*s.CanopyLight)*(1.-.45*s.DrainageDistance/18.);
 case Family::Ginkgo:
  if(s.Slope>.20||s.Moisture<.26||s.Moisture>.81||s.Rock>.44||s.CanopyLight<.42||s.GroundLight<.26)return 0.;
  return (.40+.60*s.CanopyLight)*(1.-.40*std::abs(s.Moisture-.54));
 }
 return 0.;
}
struct PlacementContract {double Scale=1.,ReserveM=0.;unsigned MaxPerTile=0;bool Physical=false;};
inline PlacementContract PrivateCandidate(const Form& f,const Certificate& c,const Site& s){
 if(!SourceQualified(f,c)||Habitat(f,s)<=0.)return {};
 // Native-scale only. Bounds are the actual assembled certificate, not the
 // approximate table. Physical and cosmetic forms never share root policy.
 if(f.Role==Guild::SingleFrond)return {1.,std::max(c.RootReserve,.06),6,false};
 if(f.Role==Guild::LowWoody)return {1.,c.RootReserve,2,true};
 return {1.,c.RootReserve,1,true};
}
}
