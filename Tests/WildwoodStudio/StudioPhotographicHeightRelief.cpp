#include "../../Source/UnwrittenLands/WildwoodStudio/StudioPhotographicHeightRelief.h"
#include <cassert>
#include <set>
#include <iostream>
using namespace WildwoodStudio;
int main(){
 const auto terrain=[](double x,double y){TerrainSample h;h.Valid=true;h.HeightM=.05*x+.03*y;h.NormalZ=.998;h.NormalX=-.05;h.NormalY=-.03;h.Slope=.058;h.Moisture=.65;h.CanopyPotential=.72;h.RockPotential=.10;h.Exposure=.22;return h;};
 const auto clear=[](double,double,double){return true;};
 const auto raw=[](double u,double v){return .5+.45*std::sin(u*6.283185307179586)*std::cos(v*6.283185307179586);};
 const auto sites=PhotographicRelief::SelectNearby(231,0,0,terrain,clear);
 assert(!sites.empty()&&sites.size()<=PhotographicRelief::NearPatchCap);
 std::set<std::uint64_t> ids;double area=0.;unsigned tris=0,patches=0;
 for(const auto& q:sites){assert(ids.insert(q.Id).second);const auto p=PhotographicRelief::Build(q,terrain,clear,raw);
  if(p.Indices.empty())continue;
  ++patches;
  assert(p.MaxRise<=PhotographicRelief::MaxRiseM+1.e-10);
  for(const auto& v:p.Vertices){assert(std::abs(v.ActualFloor-terrain(v.X,v.Y).HeightM)<1.e-9);assert(v.Z>=v.ActualFloor&&v.Z-v.ActualFloor<=.01800001);assert(v.U==v.X*.5&&v.V==v.Y*.5);}
  for(auto i:p.Indices){assert(i<p.Vertices.size());}
  assert(p.Indices.size()%3==0);
  for(std::size_t i=0;i<p.Indices.size();i+=3){const auto&a=p.Vertices[p.Indices[i]],&b=p.Vertices[p.Indices[i+1]],&c=p.Vertices[p.Indices[i+2]];assert((b.X-a.X)*(c.Y-a.Y)-(b.Y-a.Y)*(c.X-a.X)<0.);}
  area+=p.SurfaceEnvelopeM2;tris+=unsigned(p.Indices.size()/3);
 }
 assert(patches>0&&area>1.&&tris<=PhotographicRelief::TriangleCap);
 const auto wet=[&](double x,double y){auto h=terrain(x,y);h.Wet=true;return h;};
 assert(PhotographicRelief::SelectNearby(231,0,0,wet,clear).empty());
 assert(PhotographicRelief::SelectNearby(231,0,0,terrain,[](double,double,double){return false;}).empty());
 assert(PhotographicRelief::Build(sites[0],terrain,clear,[](double,double){return -1.;}).Indices.empty());
 std::cout<<"Photographic relief geometry "<<patches<<" patches "<<area<<" supported envelope m2 "<<tris<<" triangles\n";
}
