#pragma once
#include "ForestArt.h"
namespace WildwoodStudio::HanamiFloorClastAssemblies {
namespace A=ForestArt;
// Separate physical-source decorative floor tier. The actual native owner
// must provide real source LOD cost and verify terrain support before any
// registration; these are not invented live tree-root connections or larger
// obstacles on the walk route.
inline constexpr unsigned MaxAssemblies=8,MaxChildren=28,MaxLod0=180000;
struct Source{A::Role Kind=A::Role::Moss;unsigned Variant=0;A::ScanDimensions Bounds;unsigned ActualLod0=0;};
struct Child{A::Placement Pose;unsigned Lod0=0;double Crest=0.;};
struct Plan{unsigned Eligible=0,Rejected=0,Groups=0,Triangles=0;std::vector<Child> Children;};
inline bool Valid(const Source& S){return S.Bounds.Valid()&&S.ActualLod0>0&&S.ActualLod0<=MaxLod0&&(S.Kind==A::Role::Root||S.Kind==A::Role::Moss||S.Kind==A::Role::Stone)&&S.Variant<A::Variants(S.Kind);}
template<class Query,class Clear> Plan Build(int tx,int ty,std::uint64_t seed,const Query& Sample,const Clear& ClearRoute,const std::vector<Source>& Sources,const std::vector<A::Placement>& canonical,const std::vector<A::Placement>& crowns,unsigned ChildLimit=MaxChildren){
 Plan Out;struct Opportunity{std::uint64_t Id,Parent;double X,Y,Yaw,Weight;};std::vector<Opportunity> Choices;
 const double left=tx*A::TileM,bottom=ty*A::TileM;
 const auto Habitat=[](const A::Site& h){return A::Safe(h,.35,2.8)&&!h.Wet&&!h.Channel&&h.WaterDepthM<=.001&&h.Biome.Active&&h.Moisture>=.32&&h.Moisture<=.9&&h.CanopyPotential>=.30&&h.RockPotential<=.62;};
 const auto Key=[&](std::uint64_t id,unsigned a){return A::Mix(seed^id^A::Mix(0xa671d10ull+a));};
 for(const auto& root:crowns){if(!A::Mature(root.Kind)||!root.Id||root.X<left-4.||root.X>left+A::TileM+4.||root.Y<bottom-4.||root.Y>bottom+A::TileM+4.)continue;
  // Independent patches follow real local current parent and moisture,
  // never viewport position, no random scattered boulders.
  for(unsigned k=0;k<5;++k){const auto id=Key(root.Id,k);const double yaw=root.Yaw+2.*A::Pi*(double(k)+.30*A::Unit(id^1ull))/5.;
   const double radius=std::max(1.2,root.HeelRadiusM+.65)+.9*A::Unit(id^2ull),x=root.X+radius*std::cos(yaw),y=root.Y+radius*std::sin(yaw);
   if(x<left+1.||x>left+A::TileM-1.||y<bottom+1.||y>bottom+A::TileM-1.)continue;
   auto h=Sample(x,y);if(!Habitat(h))continue;
   double concavity=0.;bool ring=true;
   for(unsigned i=0;i<8;++i){const double a=A::Pi*.25*i,dx=.5*std::cos(a),dy=.5*std::sin(a);const auto q=Sample(x+dx,y+dy);if(!Habitat(q)){ring=false;break;}
    concavity+=q.HeightM-(h.HeightM-(h.NormalX*dx+h.NormalY*dy)/h.NormalZ);}
   if(!ring||concavity<-.12)continue;
   const double patch=A::Region(x,y,4.,seed,0xa671d11ull);
   if(patch<.34||A::Unit(id^3ull)>.24+.55*patch+.15*h.Moisture)continue;
   ++Out.Eligible;Choices.push_back({id,root.Id,x,y,yaw,h.Moisture+.3*patch+.2*h.CanopyPotential+std::clamp(concavity,-.1,.2)});
  }
 }
 std::sort(Choices.begin(),Choices.end(),[](const auto& a,const auto& b){return a.Weight!=b.Weight?a.Weight>b.Weight:a.Id<b.Id;});
 for(const auto& C:Choices){if(Out.Groups>=MaxAssemblies||Out.Children.size()>=std::min(MaxChildren,ChildLimit))break;
  const auto Old=Out.Children.size();const auto BudgetBefore=Out.Triangles;
  for(unsigned child=0;child<4;++child){const auto id=Key(C.Id,100+child);const auto Kind=child==0?A::Role::Root:(child==3&&A::Unit(id^2ull)<.35?A::Role::Stone:A::Role::Moss);
   const double along=child==0?0.:.42+.26*(child-1),side=child==0?0.:(child&1?.51:-.51);
   const double x=C.X+along*std::cos(C.Yaw)-side*std::sin(C.Yaw),y=C.Y+along*std::sin(C.Yaw)+side*std::cos(C.Yaw);
   const auto h=Sample(x,y);if(!Habitat(h)){++Out.Rejected;continue;}
   std::vector<const Source*> eligible;for(const auto& S:Sources)if(Valid(S)&&S.Kind==Kind&&S.ActualLod0<=MaxLod0-Out.Triangles)eligible.push_back(&S);
   if(eligible.empty()){++Out.Rejected;continue;}
   // Native source scale is proportional, never stretch a root or make a
   // centimetre moss sprig into a boulder. Exposed crest is geometric.
   const auto& S=*eligible[std::size_t(id)%eligible.size()];
   const double target=Kind==A::Role::Root?.92+.27*A::Unit(id^4ull):.28+.14*A::Unit(id^4ull);
   const double bury=Kind==A::Role::Root?.020:.025;
   const double scale=std::min({target/std::max(S.Bounds.WidthM,S.Bounds.DepthM),Kind==A::Role::Root?.80:.23,(.112+bury)/S.Bounds.HeightM});
   const double crest=S.Bounds.HeightM*scale-bury;
   if(crest<.035||crest>.115||scale<=0.){++Out.Rejected;continue;}
   const double yaw=C.Yaw+(Kind==A::Role::Root?.18*(A::Unit(id^5ull)-.5):2.*A::Pi*A::Unit(id^5ull));
   const double radius=.5*std::hypot(S.Bounds.WidthM,S.Bounds.DepthM)*scale+.015;
   if(x-radius<left||x+radius>left+A::TileM||y-radius<bottom||y+radius>bottom+A::TileM){++Out.Rejected;continue;}
   A::Placement P{id,C.Id,A::Assembly::TrunkGrove,Kind,S.Variant,x,y,h.HeightM-bury,h.NormalX,h.NormalY,h.NormalZ,yaw,scale,0.,radius,bury,A::Contact::None,C.Parent};
   // Root/stone stock cannot become a second independent physical blocker.
   // Full oriented source bounds and actual terrain support are necessary;
   // no piece may bridge a hole, wet face, slope or existing root/plant.
   bool fit=ClearRoute(P);
   const double u=std::cos(yaw),v=std::sin(yaw),length=.5*S.Bounds.WidthM*scale,width=.5*S.Bounds.DepthM*scale;
   for(double l:{-1.,0.,1.})for(double w:{-1.,0.,1.}){const double dx=l*length*u-w*width*v,dy=l*length*v+w*width*u;const auto q=Sample(x+dx,y+dy);
    const double expected=h.HeightM-(h.NormalX*dx+h.NormalY*dy)/h.NormalZ;
    fit&=Habitat(q)&&std::abs(q.HeightM-expected)<=.014;
   }
   const auto Block=[&](const A::Placement& Q){return P.Id==Q.Id||A::PhysicalConflict(P,Q)||(std::hypot(P.X-Q.X,P.Y-Q.Y)<P.HeelRadiusM+Q.HeelRadiusM+.025);};
   fit&=!std::any_of(canonical.begin(),canonical.end(),Block)&&!std::any_of(crowns.begin(),crowns.end(),Block)&&!std::any_of(Out.Children.begin(),Out.Children.end(),[&](const Child& Q){return Block(Q.Pose);});
   if(!fit){++Out.Rejected;continue;}
   Out.Children.push_back({P,S.ActualLod0,crest});Out.Triangles+=S.ActualLod0;if(Out.Children.size()>=std::min(MaxChildren,ChildLimit))break;
  }
  // A real root/stone cluster requires two independently support-seated
  // members, not an isolated scatter item. No retained partial fake group.
  if(Out.Children.size()<Old+2){Out.Children.resize(Old);Out.Triangles=BudgetBefore;continue;}++Out.Groups;
 }
 return Out;
}
}
