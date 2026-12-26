#pragma once
#include <cstdint>
namespace WildwoodStudio::HanamiPreview02 {
using Mask=std::uint32_t;
enum Feature:Mask {PhysicalRelief=1u,GreenMap=2u,BroadField=4u,DenseDryLitter=8u,BloomPockets=128u,ForestHummocks=256u,GroundGuildRecovery=2048u};
inline constexpr Mask Off=0u,Control=PhysicalRelief,Composed=PhysicalRelief|GreenMap|BroadField|DenseDryLitter;
// Fixed experimental fixture only, never an owner mask.
inline constexpr Mask TransformationControl=Control|ForestHummocks,Transformation=Composed|BloomPockets|ForestHummocks;
inline constexpr Mask GroundGuildCandidate=Transformation|GroundGuildRecovery; // independent matched grouped fixture only
enum Kind {Other,Fixture,Owner,Owner03};
struct Request {Kind Profile=Other;Mask Requested=Off;bool Explicit=false,ExactProject=false,SeparateSave=false,ExactManifest=false,Unattended=false,ForbiddenSwitch=false,SameDLL=false,ActualReviewed=false;};
constexpr Mask Admit(const Request& r){
 if(!r.Explicit||!r.ExactProject||!r.SeparateSave||!r.ExactManifest||!r.SameDLL||r.ForbiddenSwitch)return Off;
 if(r.Profile==Fixture&&r.Unattended&&(r.Requested==Control||r.Requested==Composed||r.Requested==TransformationControl||r.Requested==Transformation||r.Requested==GroundGuildCandidate))return r.Requested;
 if(r.Profile==Owner&&!r.Unattended&&r.Requested==Composed&&r.ActualReviewed)return Composed;
 // A separate exact reviewed owner recipe. Existing owner15 and fixtures unchanged.
 if(r.Profile==Owner03&&!r.Unattended&&r.Requested==GroundGuildCandidate&&r.ActualReviewed)return GroundGuildCandidate;
 return Off;
}
// Disposable combined visual fixture: never a release/owner mask.
// Real per-feature native readbacks are required during the fixture, not
// separate prior native experiments. Usual exact source/DLL manifest remains mandatory.
enum class WorldCompositeArm:unsigned {Off,Reference,Candidate};
constexpr bool AdmitWorldComposite(WorldCompositeArm arm,Mask mask,bool fixture,bool unattended,bool exactManifest,bool separateDiagnostics){
 if(arm==WorldCompositeArm::Off)return false;
 return fixture&&unattended&&exactManifest&&separateDiagnostics&&
  ((arm==WorldCompositeArm::Reference&&mask==Transformation)||(arm==WorldCompositeArm::Candidate&&mask==GroundGuildCandidate));
}
// Full-route landscape experiment. Both arms have identical requested
// ground-role and material features; the dry terrain recipe alone differs.
// New geometry and route may differ, never a same-camera claim.
enum class LandscapeArm:unsigned {Off,Reference,Candidate};
constexpr bool AdmitLandscape(LandscapeArm arm,Mask mask,bool fixture,bool unattended,bool exactManifest,bool fullGroup,bool valleyWitness,bool valleyCandidate,bool asyncRoute){
 return arm!=LandscapeArm::Off&&mask==GroundGuildCandidate&&fixture&&unattended&&exactManifest&&fullGroup&&valleyWitness&&asyncRoute&&
   (valleyCandidate==(arm==LandscapeArm::Candidate));
}
constexpr bool Has(Mask m,Feature f){return (m&f)!=0;}
constexpr bool UsesMeso(Mask m){return Has(m,PhysicalRelief)&&!Has(m,ForestHummocks);}
// One floor construction owner per due update. Unscheduled tile ticks
// remain available to petals; neither owner can starve the other at low FPS.
struct FloorTurn {bool Dense=false,Petals=false;};
constexpr FloorTurn SelectFloorTurn(bool tileDue,bool& nextDense){
 if(!tileDue)return {false,true};
 const bool dense=nextDense;nextDense=!nextDense;return {dense,!dense};
}

// Qualification sequencing is a fixture route, not another feature bit.
enum class GroupPhase:unsigned {None,Long,Geography,Forest,Field,Done};
constexpr GroupPhase NextGroupPhase(Mask Features,GroupPhase Phase){
    if(Features!=Control&&Features!=Composed&&Features!=TransformationControl&&Features!=Transformation&&Features!=GroundGuildCandidate)return GroupPhase::None;
    switch(Phase){
    case GroupPhase::Long:return (Features==Composed||Features==Transformation||Features==GroundGuildCandidate)?GroupPhase::Geography:GroupPhase::Forest;
    case GroupPhase::Geography:return (Features==Composed||Features==Transformation||Features==GroundGuildCandidate)?GroupPhase::Forest:GroupPhase::None;
    case GroupPhase::Forest:return GroupPhase::Field;
    case GroupPhase::Field:return GroupPhase::Done;
    default:return GroupPhase::None;
    }
}
}
