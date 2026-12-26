#pragma once
#include <cstdint>
namespace WildwoodStudio::HanamiPreview02 {
using Mask=std::uint32_t;
enum Feature:Mask {PhysicalRelief=1u,GreenMap=2u,BroadField=4u,DenseDryLitter=8u,BloomPockets=128u,ForestHummocks=256u,MeadowGeographySurvey=512u,WideMeadowTerrain=1024u};
inline constexpr Mask Off=0u,Control=PhysicalRelief,Composed=PhysicalRelief|GreenMap|BroadField|DenseDryLitter;
// Fixed experimental fixture only, never an owner mask.
inline constexpr Mask TransformationControl=Control|ForestHummocks,Transformation=Composed|BloomPockets|ForestHummocks;
// Two explicit, fixture-only landscape arms. BOTH keep the same real
// ground pigment/grass source budget; neither stacks meso or hummocks.
inline constexpr Mask MeadowGeographyControl=MeadowGeographySurvey|GreenMap|BroadField;
inline constexpr Mask MeadowGeographyCandidate=MeadowGeographyControl|WideMeadowTerrain;
constexpr bool IsMeadowGeography(Mask m){return m==MeadowGeographyControl||m==MeadowGeographyCandidate;}
enum Kind {Other,Fixture,Owner};
struct Request {Kind Profile=Other;Mask Requested=Off;bool Explicit=false,ExactProject=false,SeparateSave=false,ExactManifest=false,Unattended=false,ForbiddenSwitch=false,SameDLL=false,ActualReviewed=false;};
constexpr Mask Admit(const Request& r){
 if(!r.Explicit||!r.ExactProject||!r.SeparateSave||!r.ExactManifest||!r.SameDLL||r.ForbiddenSwitch)return Off;
 if(r.Profile==Fixture&&r.Unattended&&(r.Requested==Control||r.Requested==Composed||r.Requested==TransformationControl||r.Requested==Transformation||IsMeadowGeography(r.Requested)))return r.Requested;
 if(r.Profile==Owner&&!r.Unattended&&r.Requested==Composed&&r.ActualReviewed)return Composed;
 return Off;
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
enum class GroupPhase:unsigned {None,Long,Geography,Forest,Field,Done,NamedWater};
constexpr GroupPhase NextGroupPhase(Mask Features,GroupPhase Phase,bool NamedWater=false){
    if(Features!=Control&&Features!=Composed&&Features!=TransformationControl&&Features!=Transformation)return GroupPhase::None;
    switch(Phase){
    case GroupPhase::Long:return (Features==Composed||Features==Transformation)?GroupPhase::Geography:GroupPhase::Forest;
    case GroupPhase::Geography:return (Features==Composed||Features==Transformation)?GroupPhase::Forest:GroupPhase::None;
    case GroupPhase::Forest:return GroupPhase::Field;
    case GroupPhase::Field:return NamedWater&&Features==Transformation?GroupPhase::NamedWater:GroupPhase::Done;
    case GroupPhase::NamedWater:return NamedWater&&Features==Transformation?GroupPhase::Done:GroupPhase::None;
    default:return GroupPhase::None;
    }
}
}
