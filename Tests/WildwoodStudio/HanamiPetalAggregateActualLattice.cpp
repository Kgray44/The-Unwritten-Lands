#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiPetalAggregateSurface.h"
#include <cassert>
#include <cstdio>
#include <fstream>
namespace A=WildwoodStudio::PetalAggregate;namespace B=WildwoodStudio::BedrockTriangleSeat;
int main(int argc,char** argv){
 assert(argc==2);A::Atlas atlas;atlas.ExactSourceProof=true;
 std::ifstream in(argv[1],std::ios::binary);
 in.read(reinterpret_cast<char*>(atlas.SourceDigest.data()),atlas.SourceDigest.size());
 in.read(reinterpret_cast<char*>(atlas.MaterialAtlasDigest.data()),atlas.MaterialAtlasDigest.size());
 in.read(reinterpret_cast<char*>(atlas.HeightM.data()),sizeof(atlas.HeightM));
 in.read(reinterpret_cast<char*>(atlas.AlphaArea.data()),sizeof(atlas.AlphaArea));
 assert(in&&in.peek()==std::char_traits<char>::eof()&&atlas.Valid());
 double maxh=0.,alpha=0.;for(unsigned i=0;i<atlas.HeightM.size();++i){maxh=std::max(maxh,double(atlas.HeightM[i]));alpha+=double(atlas.AlphaArea[i]);}alpha/=double(atlas.AlphaArea.size());
 assert(maxh>.005&&maxh<.006&&alpha>.86&&alpha<.88);
 A::Patch p{42,-14,-14,28,28};p.TerrainDigest[0]=1;
 const auto ground=[](double x,double y){return 2.+.08*x+.04*y;};
 const auto query=[&](double x,double y){return A::Site{true,false,false,ground(x,y),.09,.996};};
 const auto permit=[](double x,double y,double,double){return !(x<-.07&&y<-.07);};
 const auto v=[&](double x,double y){return B::TerrainVertex{{x,y,ground(x,y)},0.,0.,false};};
 const B::Facet f1{v(-1,-1),v(1,-1),v(1,1)},f2{v(-1,-1),v(1,1),v(-1,1)};
 const auto visit=[&](B::Box,auto fn){return fn(f1)&&fn(f2);};
 const auto near=A::Build(p,atlas,p.TerrainDigest,1,query,permit,visit);
 const auto far=A::Build(p,atlas,p.TerrainDigest,4,query,permit,visit);
 assert(near.Valid&&far.Valid&&near.Id==far.Id&&near.CanonicalCells==far.CanonicalCells&&near.FineCells==far.FineCells);
 assert(near.FineCells>600&&near.FineCells<784&&far.Triangles.size()<=near.Triangles.size());
 assert(near.SourceAlphaAreaM2==far.SourceAlphaAreaM2&&near.AreaM2==far.AreaM2);
 double maxError=0.;unsigned shared=0;
 for(int j=0;j<=p.H;++j)for(int i=0;i<=p.W;++i){
  double x=(p.X+i)*A::PitchM,y=(p.Y+j)*A::PitchM,n=0.,f=0.;bool a=A::ReadTop(near,x,y,n),b=A::ReadTop(far,x,y,f);
  assert(a==b);if(a){++shared;maxError=std::max(maxError,std::abs(n-f));assert(n>=ground(x,y)-.00005&&f>=ground(x,y)-.00005);}
 }
 assert(shared>600&&maxError<=A::MaximumLodSourceErrorM+.00005);
 double ignored=0.;assert(!A::ReadTop(near,-.115,-.115,ignored)&&!A::ReadTop(far,-.115,-.115,ignored));
 A::Patch neighbour=p;neighbour.Id=43;neighbour.X+=p.W;
 const auto other=A::Build(neighbour,atlas,p.TerrainDigest,2,query,permit,visit);
 assert(other.Valid);unsigned edge=0;
 for(int j=0;j<=p.H;++j){double x=(p.X+p.W)*A::PitchM,y=(p.Y+j)*A::PitchM,n=0.,o=0.;if(A::ReadTop(far,x,y,n)&&A::ReadTop(other,x,y,o)){assert(std::abs(n-o)<=.00005);++edge;}}
 assert(edge==29);
 auto badDigest=p.TerrainDigest;badDigest[0]=2;assert(!A::Build(p,atlas,badDigest,1,query,permit,visit).Valid);
 auto badAtlas=atlas;badAtlas.ExactSourceProof=false;assert(!A::Build(p,badAtlas,p.TerrainDigest,1,query,permit,visit).Valid);
 assert(!A::Build(p,atlas,p.TerrainDigest,3,query,permit,visit).Valid);
 auto wet=f1;for(auto& x:wet)x.Water=x.Position.Z+.03;
 const auto badWet=[&](B::Box,auto fn){return fn(wet)&&fn(f2);};assert(!A::Build(p,atlas,p.TerrainDigest,4,query,permit,badWet).Valid);
 auto channel=f1;channel[0].Channel=true;
 const auto badChannel=[&](B::Box,auto fn){return fn(channel)&&fn(f2);};assert(!A::Build(p,atlas,p.TerrainDigest,4,query,permit,badChannel).Valid);
 const auto absent=[](B::Box,auto){return false;};assert(!A::Build(p,atlas,p.TerrainDigest,4,query,permit,absent).Valid);
 A::Habitat h{.8,.5,.4,.4,.1,true,true};assert(A::EcologicalCell(h,.8,.8));h.NativeFloweringOwner=false;assert(!A::EcologicalCell(h,.8,.8));
 std::printf("PETAL_AGGREGATE_ACTUAL_LATTICE max_m=%.9f alpha_mean=%.9f cells=%u near_tri=%zu far_tri=%zu shared_nodes=%u max_lod_error_m=%.9f edge=%u support_refusals=6 native=0 optical=0\n",maxh,alpha,near.FineCells,near.Triangles.size(),far.Triangles.size(),shared,maxError,edge);
}
