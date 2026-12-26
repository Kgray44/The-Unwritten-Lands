#pragma once
#include <vector>
#include <cstdint>
class UPrimitiveComponent;
namespace WildwoodStudio {class AdaptiveMesh;class TerrainField;}
namespace WildwoodStudio::HanamiBankCutbanksNative {
struct Point{double X=0.,Y=0.,Old=0.,Water=0.,LocalX=0.,LocalY=0.;bool Wet=false,Channel=false,OffRoute=false,HalfGrid=false;};
struct Transect{Point P;int Lateral=0,Along=0;};
struct Witness{std::vector<Point> Samples;std::vector<Transect> Transects;bool Prepared=false;};
bool Prepare(AdaptiveMesh&,const TerrainField&,std::uint64_t,Witness&);
bool Validate(const AdaptiveMesh&,UPrimitiveComponent&,const Witness&);
}
