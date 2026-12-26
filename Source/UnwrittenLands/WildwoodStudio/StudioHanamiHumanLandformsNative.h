#pragma once
#include <vector>
#include <cstdint>
class UPrimitiveComponent;
namespace WildwoodStudio {class AdaptiveMesh;namespace HanamiTerrainGeomorphology {struct RouteProtection;}}
namespace WildwoodStudio::HanamiHumanLandformsNative {
struct Contact{double X=0.,Y=0.,Water=0.;bool Forest=false;};
struct Witness{std::vector<float> OriginalHeights;std::vector<Contact> Contacts;unsigned Forest=0,Open=0,ForestGain=0,OpenGain=0,Loss=0;double ForestBefore=0.,ForestAfter=0.,OpenBefore=0.,OpenAfter=0.;bool Prepared=false;};
bool CaptureOriginal(const AdaptiveMesh&,Witness&);
bool Prepare(AdaptiveMesh&,const HanamiTerrainGeomorphology::RouteProtection&,std::uint64_t,Witness&);
bool Validate(const AdaptiveMesh&,UPrimitiveComponent&,const Witness&);
}
