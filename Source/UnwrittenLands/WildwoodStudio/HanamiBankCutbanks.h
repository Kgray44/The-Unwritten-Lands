#pragma once
#include "HanamiTerrainGeomorphology.h"
namespace WildwoodStudio::HanamiBankCutbanks {
// An explicit alternative physical shoreline morphology after the existing
// whole-landform source and before final millimetric refinement. The real
// clipped shore, water topology, walking routes and steep original exposures
// are immutable. Dry sediment lobes, recessed rills and scarp shoulders are
// genuine collision mesh relief, not texture or scatter. Not an erosion solver.
inline constexpr double MaxRise=1.65,MaxCut=.95,MaxAddedGrade=1.12,MaxFinalGrade=1.35;
using G=HanamiTerrainGeomorphology::XY;
struct Stats{
 std::size_t WetLocked=0,RouteLocked=0,Positive=0,Negative=0,Above30cm=0,Above50cm=0,ChangedFaces=0,SteepSeats=0;
 double HeightRise=0.,HeightCut=0.,AddedGrade=0.,FinalGrade=0.;unsigned Failure=0;
};
inline double RouteDistance(const HanamiTerrainGeomorphology::RouteProtection& r,double x,double y){
 double d=1.e9;
 // The earlier broad grade-limited strip is not a road. Preserve the exact
 // actual centerline and all ┬▒.5m sampled tangent seats, plus a real guard.
 for(const auto& s:r.Strips)d=std::min(d,HanamiTerrainGeomorphology::Distance({x,y},s.A,s.B)-std::max(.95,s.Radius-.60));
 return std::min(d,HanamiTerrainGeomorphology::Distance({x,y},r.BankPoint,r.BankPoint)-.95);
}
inline double Band(double q,double c,double width){const double u=(q-c)/width;if(std::abs(u)>=1.)return 0.;const double z=1.-u*u;return z*z;}
inline double SignedCellNoise(std::uint64_t seed,double x,double y,double pitch){
 const auto h=[&](int a,int b){return 2.*HanamiTerrainGeomorphology::Unit(seed^HanamiTerrainGeomorphology::Mix(std::uint64_t(a))^HanamiTerrainGeomorphology::Mix(std::uint64_t(b)^0x95a1e7ull))-1.;};
 const double u=x/pitch,v=y/pitch;const int i=int(std::floor(u)),j=int(std::floor(v));const double f=Smooth(0.,1.,u-i),g=Smooth(0.,1.,v-j);
 return std::lerp(std::lerp(h(i,j),h(i+1,j),f),std::lerp(h(i,j+1),h(i+1,j+1),f),g);
}
struct ShorePiece{G A,B;};
inline double Desired(std::uint64_t seed,double x,double y,double d,double clear,double rock,double bx,double by,double dx,double dy){
 // Actual clipped shore distance controls the transverse material transport
 // geometry. Coherent signed cell fields vary terrace height and recession
 // along the entire shore, avoiding equally spaced decorative ridges.
 const double n=SignedCellNoise(seed^0xc23ac4ull,x,y,5.2),m=SignedCellNoise(seed^0xcea410ull,x,y,11.2);
 const double toe=Band(d,2.2+.50*m,1.65),scarp=Band(d,4.4+.65*m,2.40),back=Band(d,7.5+.70*n,3.80);
 const double fade=Smooth(.65,1.25,d)*Smooth(.035,.20,clear)*(1.-.20*Smooth(.40,.90,rock));
 double result=fade*((.48+.57*n)*toe-(.38+.35*m)*scarp+(.58+.52*n)*back);
 // Designed natural bank landform: actual wet-heading axis, not camera.
 // An asymmetric pair of real sediment shoulders leave a traversable
 // opening between. Drainage swales are recessed around their flanks.
 const double ax=x-bx,ay=y-by,u=-ax*dy+ay*dx,v=-(ax*dx+ay*dy);
 const double select=HanamiTerrainGeomorphology::Unit(seed^0x2d4e37ull)>.5?1.:-1.;
 const double local=1.-Smooth(12.,17.,std::hypot(ax,ay));
 const double r1=Band(u,4.4*select,3.55)*Band(v,.65,3.2);
 const double r2=Band(u,-5.5*select,4.15)*Band(v,2.1,4.3);
 const double incision=Band(u,-2.7*select,1.8)*Band(v,2.7,4.9);
 const double bankToe=Band(u,7.2*select,2.5)*Band(v,-.65,2.4);
 result=std::lerp(result,fade*(1.62*r1+1.42*r2-.79*incision+.63*bankToe+.35*result),local);
 return std::clamp(result,std::max(-MaxCut,.035-clear),MaxRise);
}
inline bool Apply(AdaptiveMesh& mesh,const TerrainField& field,std::uint64_t seed,Stats& out){
 Stats s;const auto route=HanamiTerrainGeomorphology::ProtectActualWalk(mesh,field);
 const auto authored=Rosewater::FindWalk(field.GetRosewaterLayout(),[&](double x,double y){return field.SampleMesh(x,y,1.);});
 const auto bank=MappedHydraulicAnchors::Bank(authored.Bank,[&](double x,double y){return mesh.Query(x,y);},[](double,double){return true;});
 if(!route.Valid||!authored.Found||!bank){s.Failure=1;out=s;return false;}
 const auto& V=mesh.Vertices();const auto& I=mesh.Indices();if(V.empty()||I.empty()||I.size()%3)return false;
 const double yaw=bank->YawDegrees*MappedHydraulicAnchors::Pi/180.,dx=std::cos(yaw),dy=std::sin(yaw);
 const auto water=BuildWaterMesh(mesh,true);
 using BinKey=std::pair<int,int>;constexpr double Bin=8.;
 const auto bin=[](double x,double y){return BinKey{int(std::floor(x/Bin)),int(std::floor(y/Bin))};};
 std::map<BinKey,std::vector<ShorePiece>> shore;
 const auto grade=[&](unsigned a,unsigned b,unsigned c,double za,double zb,double zc){
  const double bx=mesh.X(V[b])-mesh.X(V[a]),by=mesh.Y(V[b])-mesh.Y(V[a]),cx=mesh.X(V[c])-mesh.X(V[a]),cy=mesh.Y(V[c])-mesh.Y(V[a]),D=bx*cy-by*cx;
  return std::hypot(((zb-za)*cy-(zc-za)*by)/D,(bx*(zc-za)-cx*(zb-za))/D);
 };
 std::vector<unsigned char> wet(V.size()),path(V.size()),lock(V.size());
 for(std::size_t k=0;k<V.size();++k)path[k]=RouteDistance(route,mesh.X(V[k]),mesh.Y(V[k]))<=0.;
 for(std::size_t k=0;k<I.size();k+=3){
  const std::array<unsigned,3> ids{I[k],I[k+1],I[k+2]};double h[3];bool protectWet=false,protectPath=false,anyWet=false,anyDry=false;
  for(unsigned j=0;j<3;++j){const auto& q=V[ids[j]];h[j]=double(q.WaterM)-q.HeightM;anyWet|=h[j]>0.;anyDry|=h[j]<=0.;protectWet|=q.Channel||h[j]>=-.025;protectPath|=path[ids[j]]!=0;}
  const bool oldSteep=grade(ids[0],ids[1],ids[2],V[ids[0]].HeightM,V[ids[1]].HeightM,V[ids[2]].HeightM)>1.04;
  for(const auto id:ids){if(protectWet)wet[id]=1;if(protectWet||protectPath||oldSteep)lock[id]=1;}
  if(!anyWet||!anyDry)continue;
  std::array<G,3> p{};unsigned n=0;
  for(unsigned j=0;j<3;++j){const unsigned b=(j+1)%3;if((h[j]>0.)==(h[b]>0.))continue;const auto& A=V[ids[j]];const auto& B=V[ids[b]];const double t=h[j]/(h[j]-h[b]);const G x{std::lerp(mesh.X(A),mesh.X(B),t),std::lerp(mesh.Y(A),mesh.Y(B),t)};
   if(n&&std::hypot(p[n-1].X-x.X,p[n-1].Y-x.Y)<1.e-10)continue;if(n>=p.size())return false;p[n++]=x;}
  if(n!=2||std::hypot(p[0].X-p[1].X,p[0].Y-p[1].Y)<1.e-10)continue;
  const ShorePiece z{p[0],p[1]};const auto lo=bin(std::min(z.A.X,z.B.X),std::min(z.A.Y,z.B.Y)),hi=bin(std::max(z.A.X,z.B.X),std::max(z.A.Y,z.B.Y));
  for(int y=lo.second;y<=hi.second;++y)for(int x=lo.first;x<=hi.first;++x)shore[{x,y}].push_back(z);
 }
 // Extra actual incident-triangle guard keeps wet and traversable source
 // normals exactly unchanged, not merely the stage and vertex elevation.
 for(std::size_t k=0;k<I.size();k+=3)if(wet[I[k]]||wet[I[k+1]]||wet[I[k+2]]||path[I[k]]||path[I[k+1]]||path[I[k+2]])for(unsigned j=0;j<3;++j)lock[I[k+j]]=1;
 if(shore.empty())return false;
 std::vector<double> d(V.size());for(std::size_t k=0;k<V.size();++k){
  s.WetLocked+=wet[k]!=0;s.RouteLocked+=path[k]!=0;if(lock[k])continue;
  const auto& q=V[k];const double x=mesh.X(q),y=mesh.Y(q),clear=double(q.HeightM)-q.WaterM;
  if(clear<.05||clear>10.||q.DrainageM>26.)continue;
  const auto c=bin(x,y);double nearest=14.;
  for(int j=-2;j<=2;++j)for(int i=-2;i<=2;++i){const auto it=shore.find({c.first+i,c.second+j});if(it==shore.end())continue;for(const auto& e:it->second)nearest=std::min(nearest,HanamiTerrainGeomorphology::Distance({x,y},e.A,e.B));}
  if(nearest>=12.)continue;
  const double routeFade=Smooth(0.,1.10,RouteDistance(route,x,y));
  const double proposed=Desired(seed,x,y,nearest,clear,q.Rock,bank->P.X,bank->P.Y,dx,dy);
  // Existing actual dry-bank residual carries the phase of genuine sediment
  // swales and convex shoulders. Keep the large side lobes but amplify this
  // physical source phase rather than spreading uniform rise across hollows.
  const double local=1.-Smooth(7.,15.,std::hypot(x-bank->P.X,y-bank->P.Y));
  const double aligned=std::clamp(2.45*route.BankResidual(x,y,q.HeightM),-.82,1.25)*Smooth(.035,.20,clear)*Smooth(.65,1.25,nearest);
  const double shape=std::lerp(proposed,.72*proposed+aligned,local);
  d[k]=std::clamp(shape,std::max(-MaxCut,.035-clear),MaxRise)*routeFade;
 }
 // The exact same conservative signed-edge envelope as the earlier
 // landform revision; this new local scarp class deliberately permits
 // steeper non-traversable dry terrain adjacent to the protected path.
 using Edge=std::pair<unsigned,double>;std::vector<std::vector<Edge>> neighbors(V.size());
 std::vector<double> plus(V.size()),minus(V.size());
 for(std::size_t k=0;k<V.size();++k){plus[k]=std::max(0.,d[k]);minus[k]=std::max(0.,-d[k]);}
 for(std::size_t k=0;k<I.size();k+=3){
  const unsigned a=I[k],b=I[k+1],c=I[k+2];const double ax=mesh.X(V[a]),ay=mesh.Y(V[a]),bx=mesh.X(V[b]),by=mesh.Y(V[b]),cx=mesh.X(V[c]),cy=mesh.Y(V[c]);
  const double ab=std::hypot(bx-ax,by-ay),bc=std::hypot(cx-bx,cy-by),ca=std::hypot(ax-cx,ay-cy),det=std::abs((bx-ax)*(cy-ay)-(cx-ax)*(by-ay));
  if(std::min({ab,bc,ca,det})<=0.){s.Failure=2;out=s;return false;}
  const double old=grade(a,b,c,V[a].HeightM,V[b].HeightM,V[c].HeightM);
  const double budget=std::max(0.,std::min(MaxAddedGrade-.002,MaxFinalGrade-.002-old));
  const auto edge=[&](unsigned u,unsigned v,double opposite){
   const double cap=budget*det/(2.*opposite);neighbors[u].push_back({v,cap});neighbors[v].push_back({u,cap});
   if(d[u]>0.&&d[v]<0.){plus[u]=std::min(plus[u],cap*.5);minus[v]=std::min(minus[v],cap*.5);}
   else if(d[v]>0.&&d[u]<0.){plus[v]=std::min(plus[v],cap*.5);minus[u]=std::min(minus[u],cap*.5);}
  };
  edge(a,b,std::max(bc,ca));edge(b,c,std::max(ab,ca));edge(c,a,std::max(ab,bc));
 }
 const auto envelope=[&](std::vector<double>& mags){using Node=std::pair<double,unsigned>;std::priority_queue<Node,std::vector<Node>,std::greater<Node>> queue;
  for(unsigned k=0;k<mags.size();++k)queue.emplace(mags[k],k);
  while(!queue.empty()){const auto [m,at]=queue.top();queue.pop();if(m!=mags[at])continue;for(const auto& [to,cap]:neighbors[at]){const double bound=m+cap;if(bound<mags[to]){mags[to]=bound;queue.emplace(bound,to);}}}
 };
 envelope(plus);envelope(minus);std::vector<std::vector<Edge>>().swap(neighbors);
 std::vector<float> expect(V.size());
 for(std::size_t k=0;k<V.size();++k){d[k]=plus[k]-minus[k];expect[k]=float(double(V[k].HeightM)+d[k]);d[k]=double(expect[k])-V[k].HeightM;
  if(lock[k]&&d[k]!=0.){s.Failure=3;out=s;return false;}if(d[k]>0.)++s.Positive;if(d[k]<0.)++s.Negative;s.Above30cm+=std::abs(d[k])>=.30;s.Above50cm+=std::abs(d[k])>=.50;s.HeightRise=std::max(s.HeightRise,d[k]);s.HeightCut=std::max(s.HeightCut,-d[k]);
 }
 for(std::size_t k=0;k<I.size();k+=3){const unsigned a=I[k],b=I[k+1],c=I[k+2];if(d[a]==0.&&d[b]==0.&&d[c]==0.)continue;++s.ChangedFaces;
  const double added=grade(a,b,c,d[a],d[b],d[c]),finalGrade=grade(a,b,c,expect[a],expect[b],expect[c]);
  if(added>MaxAddedGrade+.0002||finalGrade>MaxFinalGrade+.0002){s.Failure=4;out=s;return false;}
  s.AddedGrade=std::max(s.AddedGrade,added);s.FinalGrade=std::max(s.FinalGrade,finalGrade);s.SteepSeats+=finalGrade>.65;
 }
 if(!mesh.ApplyContinuousDryValley([&](const AdaptiveVertex& q){return double(expect[std::size_t(&q-V.data())]);},[](const AdaptiveVertex&){return 1.;})){s.Failure=5;out=s;return false;}
 for(std::size_t k=0;k<V.size();++k)if(V[k].HeightM!=expect[k]){s.Failure=6;out=s;return false;}
 if(!ShoreBankMorphology::SameWet(water,BuildWaterMesh(mesh,true))){s.Failure=7;out=s;return false;}
 out=s;return true;
}
}
