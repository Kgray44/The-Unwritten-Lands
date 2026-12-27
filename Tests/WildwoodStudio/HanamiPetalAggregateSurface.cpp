#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiPetalAggregateSurface.h"
#include <cassert>
namespace A=WildwoodStudio::PetalAggregate;namespace B=WildwoodStudio::BedrockTriangleSeat;
int main(){
 A::Atlas Atlas;Atlas.ExactSourceProof=true;Atlas.SourceDigest[0]=1;Atlas.MaterialAtlasDigest[0]=2;
 Atlas.AlphaArea.fill(.8f);Atlas.HeightM.fill(.002f);
 A::Patch P{1,-4,-4,8,8};P.TerrainDigest[0]=3;
 const auto Query=[](double,double){return A::Site{true,false,false,2.,0.,1.};};
 const auto Permit=[](double x,double y,double,double){return !(x<-.02&&y<-.02);};
 const B::Facet F1{{{{-10,-10,2},1,3,false},{{10,-10,2},1,3,false},{{10,10,2},1,3,false}}};
 const B::Facet F2{{{{-10,-10,2},1,3,false},{{10,10,2},1,3,false},{{-10,10,2},1,3,false}}};
 const auto Visit=[&](B::Box,auto Fn){return Fn(F1)&&Fn(F2);};
 const auto Near=A::Build(P,Atlas,P.TerrainDigest,1,Query,Permit,Visit);
 const auto Far=A::Build(P,Atlas,P.TerrainDigest,4,Query,Permit,Visit);
 assert(Near.Valid&&Far.Valid&&Near.CanonicalCells==Far.CanonicalCells&&Near.FineCells==Far.FineCells);
 assert(Far.Triangles.size()<=Near.Triangles.size()&&Far.MaximumThicknessM<=.003);
 assert(Far.SourceAlphaAreaM2==Near.SourceAlphaAreaM2);
 for(const auto& V:Far.Vertices)assert(V.Position.Z>=2&&V.Position.Z<=2.003);
 const auto Invalid=[](B::Box,auto){return false;};
 assert(!A::Build(P,Atlas,P.TerrainDigest,4,Query,Permit,Invalid).Valid);
}
