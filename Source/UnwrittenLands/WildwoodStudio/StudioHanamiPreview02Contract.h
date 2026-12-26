#pragma once
#include <cstdint>
namespace WildwoodStudio::HanamiPreview02 {
using Mask=std::uint32_t;
enum Feature:Mask {PhysicalRelief=1u,GreenMap=2u,BroadField=4u,DenseDryLitter=8u};
inline constexpr Mask Off=0u,Control=PhysicalRelief,Composed=PhysicalRelief|GreenMap|BroadField|DenseDryLitter;
enum Kind {Other,Fixture,Owner};
struct Request {Kind Profile=Other;Mask Requested=Off;bool Explicit=false,ExactProject=false,SeparateSave=false,ExactManifest=false,Unattended=false,ForbiddenSwitch=false,SameDLL=false,ActualReviewed=false;};
constexpr Mask Admit(const Request& r){
 if(!r.Explicit||!r.ExactProject||!r.SeparateSave||!r.ExactManifest||!r.SameDLL||r.ForbiddenSwitch)return Off;
 if(r.Profile==Fixture&&r.Unattended&&(r.Requested==Control||r.Requested==Composed))return r.Requested;
 if(r.Profile==Owner&&!r.Unattended&&r.Requested==Composed&&r.ActualReviewed)return Composed;
 return Off;
}
constexpr bool Has(Mask m,Feature f){return (m&f)!=0;}
// Qualification sequencing is a fixture route, not another feature bit.
enum class GroupPhase:unsigned {None,Long,Geography,Forest,Field,Done};
constexpr GroupPhase NextGroupPhase(Mask Features,GroupPhase Phase){
    if(Features!=Control&&Features!=Composed)return GroupPhase::None;
    switch(Phase){
    case GroupPhase::Long:return Features==Composed?GroupPhase::Geography:GroupPhase::Forest;
    case GroupPhase::Geography:return Features==Composed?GroupPhase::Forest:GroupPhase::None;
    case GroupPhase::Forest:return GroupPhase::Field;
    case GroupPhase::Field:return GroupPhase::Done;
    default:return GroupPhase::None;
    }
}
}
