#pragma once
// Exact triangle/facet intersection contact study for open scanned rock shells.
// No inferred solid volume, no visual simplification, no climb or world claim.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <vector>
namespace WildwoodStudio::BedrockTriangleSeat {
struct P {double X=0.,Y=0.,Z=0.;};
struct TerrainVertex{P Position;double Water=0.,Drainage=0.;bool Channel=false;};
using Triangle=std::array<P,3>;using Facet=std::array<TerrainVertex,3>;
struct Indexed {std::vector<P> Points;std::vector<std::array<unsigned,3>> Triangles;};
struct Rim{std::vector<std::array<unsigned,2>> Edges;bool Valid=false;unsigned NonManifold=0,Degenerate=0,Components=0,ClosedComponents=0;};
inline bool Finite(P p){return std::isfinite(p.X)&&std::isfinite(p.Y)&&std::isfinite(p.Z);}
inline P Add(P a,P b){return {a.X+b.X,a.Y+b.Y,a.Z+b.Z};}
inline P Sub(P a,P b){return {a.X-b.X,a.Y-b.Y,a.Z-b.Z};}
inline P Mul(P a,double q){return {a.X*q,a.Y*q,a.Z*q};}
inline double Cross(P a,P b){return a.X*b.Y-a.Y*b.X;}
inline double Len2(P a){return a.X*a.X+a.Y*a.Y+a.Z*a.Z;}
inline P Cross3(P a,P b){return {a.Y*b.Z-a.Z*b.Y,a.Z*b.X-a.X*b.Z,a.X*b.Y-a.Y*b.X};}
inline Rim Boundary(const Indexed& source){
 Rim r;if(source.Points.empty()||source.Triangles.empty()||source.Triangles.size()>30000)return r;
 // Weld exactly coincident source vertices only; never move or approximate.
 std::map<std::array<double,3>,unsigned> ids;std::vector<unsigned> remap;
 for(unsigned i=0;i<source.Points.size();++i){const auto p=source.Points[i];if(!Finite(p))return r;const auto [it,inserted]=ids.emplace(std::array<double,3>{p.X,p.Y,p.Z},i);(void)inserted;remap.push_back(it->second);}
 std::map<std::array<unsigned,2>,unsigned> use;
 std::vector<unsigned> parent(source.Points.size());std::vector<bool> used(source.Points.size(),false);
 for(unsigned i=0;i<parent.size();++i)parent[i]=i;
 const auto Find=[&](unsigned i){while(parent[i]!=i){parent[i]=parent[parent[i]];i=parent[i];}return i;};
 const auto Join=[&](unsigned a,unsigned b){a=Find(a);b=Find(b);if(a!=b)parent[b]=a;};
 for(const auto& t:source.Triangles){
  if(t[0]>=remap.size()||t[1]>=remap.size()||t[2]>=remap.size())return r;
  const auto a=remap[t[0]],b=remap[t[1]],c=remap[t[2]];
  if(a==b||b==c||c==a||Len2(Cross3(Sub(source.Points[b],source.Points[a]),Sub(source.Points[c],source.Points[a])))<=1.e-20){++r.Degenerate;continue;}
  used[a]=used[b]=used[c]=true;Join(a,b);Join(a,c);
  for(auto e:{std::array<unsigned,2>{a,b},std::array<unsigned,2>{b,c},std::array<unsigned,2>{c,a}}){if(e[1]<e[0])std::swap(e[0],e[1]);++use[e];}
 }
 std::map<unsigned,unsigned> degree;for(const auto& [e,n]:use){if(n>2)++r.NonManifold;if(n==1){r.Edges.push_back(e);++degree[e[0]];++degree[e[1]];}}
 std::map<unsigned,bool> components;for(unsigned i=0;i<used.size();++i)if(used[i])components.emplace(Find(i),false);
 for(const auto& e:r.Edges)components[Find(e[0])]=true;
 r.Components=unsigned(components.size());for(const auto& x:components)if(!x.second)++r.ClosedComponents;
 r.Valid=!r.Edges.empty()&&!r.Degenerate&&!r.NonManifold&&!r.ClosedComponents&&std::all_of(degree.begin(),degree.end(),[](const auto& x){return x.second==2;});
 return r;
}
struct Pose{double X=0.,Y=0.,Yaw=0.;};
inline P Transform(P a,const Pose& pose){const double c=std::cos(pose.Yaw),s=std::sin(pose.Yaw);return {pose.X+c*a.X-s*a.Y,pose.Y+s*a.X+c*a.Y,a.Z};}
struct Box{double X0=0.,Y0=0.,X1=0.,Y1=0.;};
inline Box Bounds(P a,P b){return {std::min(a.X,b.X),std::min(a.Y,b.Y),std::max(a.X,b.X),std::max(a.Y,b.Y)};}
inline Box Bounds(const Triangle& t){return {std::min({t[0].X,t[1].X,t[2].X}),std::min({t[0].Y,t[1].Y,t[2].Y}),std::max({t[0].X,t[1].X,t[2].X}),std::max({t[0].Y,t[1].Y,t[2].Y})};}
inline std::array<double,3> Bary(P p,const Facet& f){
 const auto a=f[0].Position,b=f[1].Position,c=f[2].Position;const double d=Cross(Sub(b,a),Sub(c,a));
 if(std::abs(d)<1.e-16)return {-1.e20,-1.e20,-1.e20};
 const double u=Cross(Sub(p,a),Sub(c,a))/d,v=Cross(Sub(b,a),Sub(p,a))/d;return {1.-u-v,u,v};
}
inline bool FacetValue(P p,const Facet& f,double& ground){
 const auto b=Bary(p,f);if(*std::min_element(b.begin(),b.end())<-1.e-8)return false;
 double water=0.,drain=0.;ground=0.;
 for(unsigned k=0;k<3;++k){if(f[k].Channel)return false;ground+=b[k]*f[k].Position.Z;water+=b[k]*f[k].Water;drain+=b[k]*f[k].Drainage;}
 return std::isfinite(ground)&&std::isfinite(water)&&std::isfinite(drain)&&water-ground<=.001&&drain>=3.;
}
inline bool SegmentClip(P a,P b,const Facet& f,double& lo,double& hi){
 const auto ba=Bary(a,f),bb=Bary(b,f);lo=0.;hi=1.;
 for(unsigned k=0;k<3;++k){const double x=ba[k],d=bb[k]-x;if(std::abs(d)<1.e-15){if(x< -1.e-10)return false;continue;}
  const double t=-x/d;if(d>0.)lo=std::max(lo,t);else hi=std::min(hi,t);}
 return lo<=hi+1.e-12&&hi>=0.&&lo<=1.;
}
struct Poly{std::array<P,8> V{};unsigned Count=0;bool Valid=true;};
template<class Fn> Poly Clip(Poly p,Fn value){
 Poly o;if(!p.Valid||p.Count==0)return p;
 for(unsigned k=0;k<p.Count;++k){const P a=p.V[k],b=p.V[(k+1)%p.Count];const double x=value(a),y=value(b);const bool ia=x>=0.,ib=y>=0.;
  auto add=[&](P v){if(o.Count>=o.V.size()){o.Valid=false;return;}o.V[o.Count++]=v;};
  if(ia)add(a);if(ia!=ib){if(x==y){o.Valid=false;return o;}add(Add(a,Mul(Sub(b,a),x/(x-y))));}
 }
 return o;
}
inline double Area(const Poly& p){double a=0.;for(unsigned k=0;k<p.Count;++k)a+=Cross(p.V[k],p.V[(k+1)%p.Count]);return std::abs(a)*.5;}
inline Poly Overlap(const Triangle& t,const Facet& f){
 Poly p;p.Count=3;for(unsigned k=0;k<3;++k)p.V[k]=t[k];
 for(unsigned k=0;k<3;++k)p=Clip(p,[&](P x){return Bary(x,f)[k];});
 return p;
}
struct Fit{bool Valid=false;double Z=0.,MinRimBurial=0.,MaxRimBurial=0.,Crest=0.,ProjectedSurfaceM2=0.,VisibleSurfaceM2=0.;unsigned RimEdges=0,ExactBoundaryIntervals=0,FacetPairs=0,Intersections=0;};
// Visit(box, callback) enumerates EVERY actual adaptive terrain facet in
// intersected signed metre cells; false means incomplete coverage/cap.
template<class Visit> Fit Seat(const Indexed& source,const Rim& rim,const Pose& pose,const Visit& visit){
 Fit out;if(!rim.Valid||!std::isfinite(pose.X+pose.Y+pose.Yaw))return out;
 constexpr unsigned WorkCap=1000000;double minOffset=1.e20,maxOffset=-1.e20;
 std::vector<P> world;world.reserve(source.Points.size());for(auto v:source.Points)world.push_back(Transform(v,pose));
 // Exact interval union on each source boundary edge. Difference between
 // source and terrain is affine inside each actual facet: extrema at ends.
 for(const auto& e:rim.Edges){
  const P a=world[e[0]],b=world[e[1]];std::vector<std::array<double,2>> ranges;bool valid=true;
  if(!visit(Bounds(a,b),[&](const Facet& f){
    if(++out.FacetPairs>WorkCap){valid=false;return false;}double lo=0.,hi=0.;if(!SegmentClip(a,b,f,lo,hi))return true;
    lo=std::clamp(lo,0.,1.);hi=std::clamp(hi,0.,1.);if(hi<lo)return true;
    for(double t:{lo,hi}){const P p=Add(a,Mul(Sub(b,a),t));double g=0.;if(!FacetValue(p,f,g)){valid=false;return false;}minOffset=std::min(minOffset,g-p.Z);maxOffset=std::max(maxOffset,g-p.Z);}
    ranges.push_back({lo,hi});++out.ExactBoundaryIntervals;return true;
  })||!valid||ranges.empty())return out;
  std::sort(ranges.begin(),ranges.end(),[](const auto& x,const auto& y){return x[0]<y[0];});double end=0.;
  for(auto q:ranges){if(q[0]>end+1.e-8)return out;end=std::max(end,q[1]);}if(end<1.-1.e-8)return out;++out.RimEdges;
 }
 // Exact entire open rim buried by at least 2 cm, no forced deep skirt.
 if(minOffset>maxOffset||maxOffset-minOffset>.33)return out;
 out.Z=minOffset-.02;out.MinRimBurial=.02;out.MaxRimBurial=maxOffset-out.Z;
 // Whole projected face/terrain intersection; each polygon carries linear
 // source and ground elevation. Require complete projected coverage, dry
 // terrain under the actual mesh, actual intersection and exposed relief.
 for(const auto& ids:source.Triangles){
  Triangle t={world[ids[0]],world[ids[1]],world[ids[2]]};const double original=std::abs(Cross(Sub(t[1],t[0]),Sub(t[2],t[0])))*.5;
  // Zero-area/vertical projected faces still carry real collision. Their
  // entire projected edges must be dry and covered, not silently skipped.
  if(original<=1.e-12){
   for(unsigned k=0;k<3;++k){const P a=t[k],b=t[(k+1)%3];std::vector<std::array<double,2>> ranges;bool valid=true;
    if(!visit(Bounds(a,b),[&](const Facet& f){
     if(++out.FacetPairs>WorkCap){valid=false;return false;}double lo=0.,hi=0.;if(!SegmentClip(a,b,f,lo,hi))return true;
     lo=std::clamp(lo,0.,1.);hi=std::clamp(hi,0.,1.);if(hi<lo)return true;
     for(double u:{lo,hi}){double g=0.;if(!FacetValue(Add(a,Mul(Sub(b,a),u)),f,g)){valid=false;return false;}}
     ranges.push_back({lo,hi});return true;
    })||!valid||ranges.empty())return out;
    std::sort(ranges.begin(),ranges.end(),[](const auto& x,const auto& y){return x[0]<y[0];});double end=0.;
    for(auto q:ranges){if(q[0]>end+1.e-8)return out;end=std::max(end,q[1]);}if(end<1.-1.e-8)return out;
   }
   continue;
  }
  double covered=0.;bool valid=true;
  if(!visit(Bounds(t),[&](const Facet& f){
    if(++out.FacetPairs>WorkCap){valid=false;return false;}
    const auto poly=Overlap(t,f);if(!poly.Valid){valid=false;return false;}const double area=Area(poly);if(area<=1.e-12)return true;
    covered+=area;double low=1.e20,high=-1.e20;
    auto Diff=[&](P v){double g=0.;if(!FacetValue(v,f,g)){valid=false;return -1.e20;}return v.Z+out.Z-g;};
    for(unsigned k=0;k<poly.Count;++k){const auto value=Diff(poly.V[k]);low=std::min(low,value);high=std::max(high,value);}
    if(!valid)return false;if(low<=0.&&high>=0.)++out.Intersections;out.Crest=std::max(out.Crest,high);
    auto visible=Clip(poly,[&](P v){return Diff(v)-.10;});if(!visible.Valid||!valid){valid=false;return false;}out.VisibleSurfaceM2+=Area(visible);return true;
  })||!valid||std::abs(covered-original)>std::max(1.e-8,original*1.e-6))return out;
  out.ProjectedSurfaceM2+=original;
 }
 out.Valid=out.RimEdges==rim.Edges.size()&&out.ExactBoundaryIntervals>=out.RimEdges&&out.Intersections>0&&out.Crest>=.20&&out.VisibleSurfaceM2>=.50&&out.VisibleSurfaceM2<=out.ProjectedSurfaceM2+1.e-6;
 return out;
}
// No production promotion without actual static simple-path triangle queries,
// terrain capsule and original blocked/clear route parity plus real pacing.
struct NativeGate{bool ExactTriangles=false,StaticComplexAsSimple=false,ActualWorldQuery=false,ActualCapsule=false,ActualTerrainFit=false,ProtectedRouteParity=false,HydraulicsUnchanged=false,PreCooked=false;
 double P95QueryMs=0.,MaxGTRegistrationMs=0.,FrameP95Ms=0.;unsigned ResidentTriangles=0;
 bool Valid()const{return ExactTriangles&&StaticComplexAsSimple&&ActualWorldQuery&&ActualCapsule&&ActualTerrainFit&&ProtectedRouteParity&&HydraulicsUnchanged&&PreCooked&&
  std::isfinite(P95QueryMs+MaxGTRegistrationMs+FrameP95Ms)&&P95QueryMs>0.&&P95QueryMs<=.50&&MaxGTRegistrationMs>0.&&MaxGTRegistrationMs<=4.&&FrameP95Ms>0.&&FrameP95Ms<=16.67&&ResidentTriangles>0&&ResidentTriangles<=180000;}
};
}
