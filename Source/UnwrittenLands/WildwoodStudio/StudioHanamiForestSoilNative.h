#pragma once
#include <vector>
#include <cstdint>
class UPrimitiveComponent;
namespace WildwoodStudio {class AdaptiveMesh;namespace HanamiTerrainGeomorphology {struct RouteProtection;}}
namespace WildwoodStudio::HanamiForestSoilNative {
struct Contact{double X=0.,Y=0.,After=0.,Water=0.,Delta=0.;};
struct Witness{std::vector<Contact> Contacts;bool Prepared=false;};
bool Prepare(AdaptiveMesh&,const HanamiTerrainGeomorphology::RouteProtection&,std::uint64_t,Witness&);
bool Validate(const AdaptiveMesh&,UPrimitiveComponent&,const Witness&);
}
