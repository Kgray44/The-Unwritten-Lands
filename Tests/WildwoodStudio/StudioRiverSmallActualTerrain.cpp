#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBedrockTriangleSeat.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include <cassert>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
namespace W=WildwoodStudio;
namespace S=W::BedrockTriangleSeat;
static S::Indexed ReadExact(const char* path,unsigned nv,unsigned nt){
 std::ifstream in(path,std::ios::binary);assert(in.good());
 std::vector<unsigned char> b((std::istreambuf_iterator<char>(in)),{});
 assert(b.size()==12u+std::size_t(nv)*24u+std::size_t(nt)*12u&&std::memcmp(b.data(),"RRS1",4)==0);
 std::size_t k=4;
 auto u32=[&](){std::uint32_t n=0;for(unsigned j=0;j<4;++j)n|=std::uint32_t(b[k++])<<(j*8);return n;};
 auto real=[&](){std::uint64_t n=0;for(unsigned j=0;j<8;++j)n|=std::uint64_t(b[k++])<<(j*8);double v=0;static_assert(sizeof(v)==sizeof(n));std::memcpy(&v,&n,sizeof(v));assert(std::isfinite(v));return v;};
 assert(u32()==nv&&u32()==nt);
 S::Indexed m;for(unsigned i=0;i<nv;++i){const double x=real(),y=real(),z=real();m.Points.push_back({x,y,z});}
 for(unsigned i=0;i<nt;++i){const unsigned x=u32(),y=u32(),z=u32();assert(x<nv&&y<nv&&z<nv);m.Triangles.push_back({x,y,z});}
 assert(k==b.size());return m;
}
template<class Fn> static bool VisitExact(const W::AdaptiveMesh& m,const S::Box& box,const Fn& fn){
 const double e=m.HalfExtent();if(box.X0< -e||box.Y0< -e||box.X1>=e||box.Y1>=e)return false;
 const int width=int(e*2.);
 const int x0=std::max(0,int(std::floor(box.X0+e))-1),x1=int(std::floor(box.X1+e)),y0=std::max(0,int(std::floor(box.Y0+e))-1),y1=int(std::floor(box.Y1+e));
 const auto& v=m.Vertices();const auto& ind=m.Indices();const auto& offsets=m.CellFaceOffsets();
 if(offsets.size()!=std::size_t(width)*std::size_t(width)+1u)return false;
 for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){
  const auto cell=std::size_t(y)*std::size_t(width)+std::size_t(x);
  const auto begin=offsets[cell],end=offsets[cell+1];
  if(begin>=end||end>ind.size()||begin%3u||end%3u)return false;
  for(std::size_t i=begin;i<end;i+=3){
   S::Facet f;S::Triangle t;for(unsigned j=0;j<3;++j){const auto& q=v[ind[i+j]];t[j]={m.X(q),m.Y(q),q.HeightM};f[j]={t[j],q.WaterM,q.DrainageM,q.Channel};}
   const auto b=S::Bounds(t);
   if(b.X1<box.X0-1.e-10||b.X0>box.X1+1.e-10||b.Y1<box.Y0-1.e-10||b.Y0>box.Y1+1.e-10)continue;
   if(!fn(f))return false;
  }
 }return true;
}
int main(int argc,char** argv){
 assert(argc==4);const auto rock008=ReadExact(argv[1],2385,4616),rock009=ReadExact(argv[2],1474,2860);
 const auto rim008=S::Boundary(rock008),rim009=S::Boundary(rock009);
 assert(rim008.Valid&&rim008.Components==1&&rim008.Edges.size()==152&&rim009.Valid&&rim009.Components==1&&rim009.Edges.size()==86);
 std::ifstream Input(argv[3],std::ios::binary);assert(Input.good());std::vector<unsigned char> Bytes((std::istreambuf_iterator<char>(Input)),{});assert(Bytes.size()==4u*3u*128u*128u*2u);
 W::PhysicalMeso::Sources Src;const std::array<std::array<double,3>,3> Props{{{{2.1,.05605,.45513}},{{3.001,.18267,.29220}},{{.45,.0064,.30230}}}};std::vector<std::uint16_t> Values(128*128);
 for(unsigned K=0;K<3;++K){std::size_t I=std::size_t(K)*3*128*128*2;for(auto& Q:Values){Q=std::uint16_t(Bytes[I])|(std::uint16_t(Bytes[I+1])<<8);I+=2;}assert(Src.Maps[K].Set(Props[K][0],Props[K][1],Props[K][2],Values.data()));}assert(Src.Valid());
 W::TerrainRecipe Recipe;Recipe.Seed=UINT64_C(0x48414e414d493031);Recipe.Version=W::RosewaterTerrainVersion;Recipe.HalfExtentM=256.;Recipe.CellM=4.;Recipe.ReliefM=84.;Recipe.MicroReliefM=.42;Recipe.FineReliefM=.055;
 W::TerrainField Historical,Field;assert(Historical.Build(Recipe));Recipe.ContinuousDryValley=true;Recipe.NaturalInletBanks=true;Recipe.NaturalDryLandforms=true;assert(Field.Build(Recipe));
 W::AdaptiveMesh Mesh;W::AdaptivePlan Plan;W::PhysicalGroundRelief::Stats G;W::ForestHummocks::Stats H;W::PhysicalMeso::Stats M;W::MesoHummockComposition::Stats Compose;
 assert(W::BuildStudioAdaptive(Field,Mesh,Plan,W::StudioAdaptiveTriangleBudget,&G,&Src,&M,&H,&Historical,true,&Compose,true));

 struct Candidate{double X,Y,Yaw,Rank,WetDistance;};std::vector<Candidate> candidates;
 constexpr double Pi=3.141592653589793;
 // Current actual Bank tile (0,-6), 25 contiguous near tiles. Genuine dry,
 // low slope and near physical wet water; unchanged prior exact solid-support
 // drainage gate >=3m on ALL triangle/facet intersections. No vegetation yet.
 for(int y=-127;y<=-65;y+=2)for(int x=-31;x<=47;x+=2){
  const auto q=Mesh.Query(double(x),double(y));
  if(!q.Valid||q.Wet||q.Channel||q.DepthM>.001||q.DrainageM<3.||q.NZ<=.02||std::hypot(q.NX,q.NY)/q.NZ>.25)continue;
  double nearest=7.,yaw=0.;
  for(double radius:{1.5,3.,4.5,6.})for(unsigned j=0;j<8;++j){const double a=2.*Pi*double(j)/8.;const auto wet=Mesh.Query(x+radius*std::cos(a),y+radius*std::sin(a));if(wet.Valid&&wet.Wet&&wet.DepthM>=.10&&radius<nearest){nearest=radius;yaw=a+Pi*.5;}}
  if(nearest>6.)continue;
  const double rank=4.*(1.-q.NZ)+nearest*.035;
  candidates.push_back({double(x),double(y),yaw,rank,nearest});
 }
 std::sort(candidates.begin(),candidates.end(),[](const auto& a,const auto& b){return a.Rank!=b.Rank?a.Rank<b.Rank:a.X!=b.X?a.X<b.X:a.Y<b.Y;});
 std::cout<<"RIVER_SMALL_ACTUAL_BANK_CANDIDATES="<<candidates.size()<<" triangles="<<Plan.Triangles<<" native=0 live_clearance=0\n";std::cout.flush();
 const auto visit=[&](const S::Box& b,const auto& f){return VisitExact(Mesh,b,f);};
 unsigned total=0;
 for(unsigned id=0;id<2;++id){
  const auto& source=id==0?rock008:rock009;const auto& rim=id==0?rim008:rim009;
  unsigned tries=0,accepted=0;std::uint64_t pairs=0;std::vector<Candidate> used;
  for(const auto& c:candidates){if(accepted>=3||tries>=128)break;
   if(std::any_of(used.begin(),used.end(),[&](const auto& p){return std::hypot(p.X-c.X,p.Y-c.Y)<4.;}))continue;
   for(double angle:{0.,Pi*.5,Pi,Pi*1.5}){if(++tries>128)break;
    const S::Pose pose{c.X,c.Y,c.Yaw+angle};const auto f=S::Seat(source,rim,pose,visit);pairs+=f.FacetPairs;
    if(!f.Valid)continue;
    assert(f.RimEdges==rim.Edges.size()&&f.MinRimBurial>=.02&&f.MaxRimBurial<=.35+1.e-9&&f.Crest>=.20&&f.VisibleSurfaceM2>=.50);
    std::cout<<"RIVER_SMALL_ACTUAL_SEAT id="<<(8+id)<<" x="<<c.X<<" y="<<c.Y<<" z="<<f.Z<<" yaw="<<pose.Yaw<<" wet_distance="<<c.WetDistance<<" rim="<<f.RimEdges<<" intervals="<<f.ExactBoundaryIntervals<<" burial_min="<<f.MinRimBurial<<" burial_max="<<f.MaxRimBurial<<" crest="<<f.Crest<<" projected_source_area_sum="<<f.ProjectedSurfaceM2<<" visible_source_area_sum="<<f.VisibleSurfaceM2<<" facet_pairs="<<f.FacetPairs<<" physical_only=1\n";
    used.push_back(c);++accepted;break;
   }
  }
  total+=accepted;std::cout<<"RIVER_SMALL_ACTUAL_FORM id="<<(8+id)<<" accepted="<<accepted<<" tries="<<tries<<" facet_pairs="<<pairs<<" native_collision=0\n";std::cout.flush();
 }
 // At least one authentic form physically seats; per-form positives distinct.
 // A HOLD is valid if neither fits. Native query/capsule and optical remain
 // mandatory before even an approved research world registration.
 assert(total>0);
 std::cout<<"RIVER_SMALL_ACTUAL_SOURCE_SEAT_SCOPE_PASS total="<<total<<" native=0 collision=0 release=0\n";
}
