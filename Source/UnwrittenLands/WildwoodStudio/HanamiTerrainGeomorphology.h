#pragma once
#include "StudioAdaptiveField.h"
#include "HanamiShoreBankMorphology.h"
#include "HanamiMappedHydraulicAnchors.h"
#include <map>
#include <queue>
namespace WildwoodStudio::HanamiTerrainGeomorphology {
// Analytical terrain morphology inspired by multi-scale erosion / sediment
// redistribution and conditional terracing. Not a hydraulic flow solver or
// a texture displacement. One final signed shared physical terrain mesh.
inline constexpr double MaxRaise=1.80,MaxCut=1.20,MaxAddedGrade=.27,MaxFinalGrade=.65;
struct Stats{
 std::size_t Broad=0,Medium=0,Foot=0,ShoreSegments=0,ShoreVertices=0,Raised=0,Lowered=0,Above10cm=0,Above30cm=0,AboveHalfM=0,ProtectedFaces=0,ChangedFaces=0;
 double MaxRise=0.,MaxDepth=0.,Rms=0.,AddedGrade=0.,FinalGrade=0.;unsigned Failure=0;
};
struct XY{double X,Y;};struct Segment{XY A,B;};
inline double Distance(XY p,XY a,XY b){const double dx=b.X-a.X,dy=b.Y-a.Y,L=dx*dx+dy*dy;const double t=L>0.?std::clamp(((p.X-a.X)*dx+(p.Y-a.Y)*dy)/L,0.,1.):0.;return std::hypot(p.X-a.X-t*dx,p.Y-a.Y-t*dy);}
// Preserve existing ACTUALLY reachable samples and tangent walks as narrow
// protected corridors. No terrain flattening: old V9 height and normal are
// retained only at the already validated walk, and new physical shapes begin
// at its edge. A selected old dry point remains valid independent of re-ranking.
struct RouteProtection {
    struct Strip{XY A,B;double Radius;};std::vector<Strip> Strips;XY BankPoint{};double BankMean=0.,BankGX=0.,BankGY=0.,BankMX=0.,BankMY=0.;bool BankFit=false;XY GrovePoint{};double GroveMean=0.,GroveGX=0.,GroveGY=0.,GroveMX=0.,GroveMY=0.;bool GroveFit=false;XY FieldPoint{};double FieldMean=0.,FieldGX=0.,FieldGY=0.,FieldMX=0.,FieldMY=0.;bool FieldFit=false;bool Valid=false;
    double FieldLocal(double x,double y)const{return 1.-Smooth(4.5,10.,Distance({x,y},FieldPoint,FieldPoint));}
    double FieldResidual(double x,double y,double z)const{return FieldFit?z-(FieldMean+FieldGX*(x-FieldMX)+FieldGY*(y-FieldMY)):0.;}
    double GroveLocal(double x,double y)const{return 1.-Smooth(4.5,10.,Distance({x,y},GrovePoint,GrovePoint));}
    double GroveResidual(double x,double y,double z)const{return GroveFit?z-(GroveMean+GroveGX*(x-GroveMX)+GroveGY*(y-GroveMY)):0.;}
    // Coordinate plane fitted to actual dry terrace source samples. Existing
    // convexities gain sediment and existing hollows deepen, instead of
    // stamping a phase-opposed periodic shoulder onto the old terrace.
    double BankResidual(double x,double y,double z)const{return BankFit?z-(BankMean+BankGX*(x-BankMX)+BankGY*(y-BankMY)):0.;}
    double BankLocal(double x,double y)const{return 1.-Smooth(4.5,10.,Distance({x,y},BankPoint,BankPoint));}
    double GradeCeiling(double x,double y)const{
        if(std::max({BankLocal(x,y),GroveLocal(x,y),FieldLocal(x,y)})<=0.)return MaxFinalGrade;
        for(const auto& s:Strips)if(Distance({x,y},s.A,s.B)<=s.Radius+1.2)return .294;
        return MaxFinalGrade;
    }
    double operator()(double x,double y)const{
        if(!Valid)return 0.;double fade=1.;
        for(const auto& s:Strips)fade=std::min(fade,Smooth(s.Radius,s.Radius+2.8,Distance({x,y},s.A,s.B)));
        // Allow physically grade-budgeted dry relief inside the bank corridor.
        // Outside this specific mapped bank the earlier strict route stays fixed.
        return std::max({fade,.80*BankLocal(x,y),.72*GroveLocal(x,y),.76*FieldLocal(x,y)});
    }
};
inline RouteProtection ProtectActualWalk(const AdaptiveMesh& Mesh,const TerrainField& Field){
    RouteProtection R;const auto L=Field.GetRosewaterLayout();
    const auto Read=[&](double x,double y){return Mesh.Query(x,y);};
    const auto Physical=[&](double x,double y){const auto q=Read(x,y);TerrainSample s;if(!q.Valid)return s;
        const auto f=Field.SampleMesh(x,y,1.);s.Valid=true;s.HeightM=q.HeightM;s.WaterSurfaceM=q.WaterM;s.WaterDepthM=q.DepthM;
        s.Wet=q.Wet;s.Channel=q.Channel;s.Pond=f.Valid&&f.Pond&&q.Wet;s.NormalX=q.NX;s.NormalY=q.NY;s.NormalZ=q.NZ;s.Slope=q.NZ>0.?std::hypot(q.NX,q.NY)/q.NZ:1.e9;return s;};
    const auto Authored=Rosewater::FindWalk(L,[&](double x,double y){return Field.SampleMesh(x,y,1.);});
    const auto Walk=Rosewater::FindWalk(L,Physical);
    if(!Authored.Found||!Walk.Found||!Walk.MeadowFound)return R;
    const auto bank=MappedHydraulicAnchors::Bank(Authored.Bank,Read,[](double,double){return true;});
    const auto shore=MappedHydraulicAnchors::Shore(L,Read),outlet=MappedHydraulicAnchors::Outlet(L,Read);
    if(!bank||!shore||!outlet)return R;
    R.BankPoint={bank->P.X,bank->P.Y};
    std::vector<std::array<double,3>> dry;
    for(double y=-4.;y<=4.;y+=.5)for(double x=-4.;x<=4.;x+=.5){
        const double px=R.BankPoint.X+x,py=R.BankPoint.Y+y;const auto q=Read(px,py);
        if(!q.Valid||q.Wet||q.Channel)continue;
        dry.push_back({px,py,q.HeightM});R.BankMX+=px;R.BankMY+=py;R.BankMean+=q.HeightM;
    }
    if(dry.size()<16)return R;
    R.BankMX/=double(dry.size());R.BankMY/=double(dry.size());R.BankMean/=double(dry.size());
    double xx=0.,yy=0.,xy=0.,xz=0.,yz=0.;
    for(const auto& q:dry){const double x=q[0]-R.BankMX,y=q[1]-R.BankMY,z=q[2]-R.BankMean;
        xx+=x*x;yy+=y*y;xy+=x*y;xz+=x*z;yz+=y*z;}
    const double den=xx*yy-xy*xy;if(den<=1.e-9)return R;
    R.BankGX=(xz*yy-yz*xy)/den;R.BankGY=(yz*xx-xz*xy)/den;R.BankFit=true;
    R.GrovePoint={Walk.Grove.X,Walk.Grove.Y};dry.clear();
    for(double y=-4.;y<=4.;y+=.5)for(double x=-4.;x<=4.;x+=.5){
        const double px=R.GrovePoint.X+x,py=R.GrovePoint.Y+y;const auto q=Read(px,py);
        if(!q.Valid||q.Wet||q.Channel)continue;
        dry.push_back({px,py,q.HeightM});R.GroveMX+=px;R.GroveMY+=py;R.GroveMean+=q.HeightM;
    }
    if(dry.size()<16)return R;
    R.GroveMX/=double(dry.size());R.GroveMY/=double(dry.size());R.GroveMean/=double(dry.size());
    xx=yy=xy=xz=yz=0.;
    for(const auto& q:dry){const double x=q[0]-R.GroveMX,y=q[1]-R.GroveMY,z=q[2]-R.GroveMean;
        xx+=x*x;yy+=y*y;xy+=x*y;xz+=x*z;yz+=y*z;}
    const double groveDen=xx*yy-xy*xy;if(groveDen<=1.e-9)return R;
    R.GroveGX=(xz*yy-yz*xy)/groveDen;R.GroveGY=(yz*xx-xz*xy)/groveDen;R.GroveFit=true;
    R.FieldPoint={Walk.Meadow.X,Walk.Meadow.Y};dry.clear();
    for(double y=-4.;y<=4.;y+=.5)for(double x=-4.;x<=4.;x+=.5){
        const double px=R.FieldPoint.X+x,py=R.FieldPoint.Y+y;const auto q=Read(px,py);
        if(!q.Valid||q.Wet||q.Channel)continue;
        dry.push_back({px,py,q.HeightM});R.FieldMX+=px;R.FieldMY+=py;R.FieldMean+=q.HeightM;
    }
    if(dry.size()<16)return R;
    R.FieldMX/=double(dry.size());R.FieldMY/=double(dry.size());R.FieldMean/=double(dry.size());
    xx=yy=xy=xz=yz=0.;
    for(const auto& q:dry){const double x=q[0]-R.FieldMX,y=q[1]-R.FieldMY,z=q[2]-R.FieldMean;
        xx+=x*x;yy+=y*y;xy+=x*y;xz+=x*z;yz+=y*z;}
    const double fieldDen=xx*yy-xy*xy;if(fieldDen<=1.e-9)return R;
    R.FieldGX=(xz*yy-yz*xy)/fieldDen;R.FieldGY=(yz*xx-xz*xy)/fieldDen;R.FieldFit=true;
    const auto Point=[](const Rosewater::Point& p){return XY{p.X,p.Y};};
    const auto Add=[&](XY a,XY b,double radius){R.Strips.push_back({a,b,radius});};
    Add(Point(Walk.Approach),Point(Walk.Grove),1.5);Add(Point(Walk.Grove),Point(Walk.Bank),1.5);
    Add(Point(Walk.Meadow),Point(Walk.Meadow),1.5);Add(Point(Authored.Approach),Point(Authored.Approach),1.5);
    // The exact same dry tangent criterion as the pre-existing source anchor
    // finder. Select a genuine already-admitted old line, not a new path.
    const auto Tangent=[&](const MappedHydraulicAnchors::Anchor& A,bool lake){
        const double yaw=A.YawDegrees*MappedHydraulicAnchors::Pi/180.;
        const std::array<double,4> offsets{90.,-90.,135.,-135.};
        for(unsigned i=0;i<(lake?4u:2u);++i){const double angle=yaw+offsets[i]*MappedHydraulicAnchors::Pi/180.,dx=std::cos(angle),dy=std::sin(angle),length=lake?8.:3.5;
            bool safe=true;for(double d=0.;d<=length&&safe;d+=.5)for(double side:{-.5,0.,.5}){
                if(!lake&&side!=0.)continue;
                if(!MappedHydraulicAnchors::Dry(Read(A.P.X+dx*d-dy*side,A.P.Y+dy*d+dx*side))){safe=false;break;}}
            if(safe){Add(Point(A.P),{A.P.X+dx*length,A.P.Y+dy*length},lake?2.0:1.5);return true;}
        }
        return false;
    };
    R.Valid=Tangent(*bank,false)&&Tangent(*shore,true)&&Tangent(*outlet,false);return R;
}
inline double Kernel(double u,double v){const double d=std::max(0.,1.-u*u-v*v);return d*d*d;}
inline std::uint64_t Mix(std::uint64_t n){n^=n>>30;n*=UINT64_C(0xbf58476d1ce4e5b9);n^=n>>27;n*=UINT64_C(0x94d049bb133111eb);return n^(n>>31);}
inline double Unit(std::uint64_t k){return double(Mix(k)>>11)/9007199254740992.;}
struct Feature{bool Valid=false;double X=0.,Y=0.,DX=1.,DY=0.,Along=0.,Across=0.,Rise=0.,Cut=0.;unsigned Kind=0;};
struct Lattice{double Pitch=0.;int Lo=0,Hi=0,Side=0;std::vector<Feature> Features;};
template<class RouteFade> Lattice BuildLattice(const AdaptiveMesh& mesh,std::uint64_t seed,double pitch,unsigned tier,const RouteFade& route,std::size_t& count){
 Lattice L;L.Pitch=pitch;L.Lo=int(std::floor(-mesh.HalfExtent()/pitch))-2;L.Hi=int(std::ceil(mesh.HalfExtent()/pitch))+2;L.Side=L.Hi-L.Lo+1;L.Features.resize(std::size_t(L.Side)*L.Side);
 for(int j=L.Lo;j<=L.Hi;++j)for(int i=L.Lo;i<=L.Hi;++i){
  const auto key=Mix(seed^Mix(std::uint64_t(i))^Mix(std::uint64_t(j)^0x87dad1ull)^Mix(tier));
  const double x=(i+.5+.55*(Unit(key^1)-.5))*pitch,y=(j+.5+.55*(Unit(key^2)-.5))*pitch;
  const auto q=mesh.Query(x,y);if(!q.Valid||q.Channel||q.Wet||q.HeightM-q.WaterM<.09||q.NZ<=0.)continue;
  const double g=std::hypot(q.NX,q.NY)/q.NZ;if(g>.54)continue;
  const double forest=Smooth(.23,.65,q.Canopy),open=(1.-Smooth(.36,.74,q.Canopy))*Smooth(.20,.60,q.Moisture),rock=Smooth(.18,.52,q.Rock);
  const double habitat=(.20+.55*forest+.45*open)*(1.-.45*rock)*Smooth(.10,.35,q.Moisture);
  if(Unit(key^3)>.28+.70*habitat)continue;
  // Direction down the actual physical plane: sediment toes below ridge,
  // gullies follow descent, lobes across it. Flat-ground direction only
  // derives deterministically from the signed world cell.
  const double norm=std::hypot(q.NX,q.NY);const double angle=6.283185307179586*Unit(key^4);
  Feature f;f.Valid=true;f.X=x;f.Y=y;f.DX=norm>.025?q.NX/norm:std::cos(angle);f.DY=norm>.025?q.NY/norm:std::sin(angle);
  const double nature=Unit(key^5),r=Unit(key^6),t=Unit(key^7);
  f.Kind=(q.Moisture>.43&&g>.055&&nature<.42)?1u:forest>.40&&nature<.74?2u:rock>.37?3u:0u;
  if(tier==0){f.Along=pitch*(.90+.48*r);f.Across=pitch*(.65+.60*t);f.Rise=(.67+1.05*Unit(key^8))*(.76+.24*habitat);f.Cut=.48+.78*Unit(key^9);}
  else if(tier==1){f.Along=pitch*(.85+.35*r);f.Across=pitch*(.58+.45*t);f.Rise=.20+.49*Unit(key^8);f.Cut=.15+.32*Unit(key^9);}
  else{f.Along=pitch*(.75+.35*r);f.Across=pitch*(.52+.35*t);f.Rise=.075+.18*Unit(key^8);f.Cut=.065+.13*Unit(key^9);}
  if(f.Kind==1){f.Along*=1.18;f.Across*=.72;f.Cut*=1.15;}
  // Dry rootable hollow ridges, not biology or moving erosion simulation.
  const double protect=route(x,y);f.Rise*=.55+.45*protect;f.Cut*=.55+.45*protect;
  L.Features[std::size_t(j-L.Lo)*L.Side+std::size_t(i-L.Lo)]=f;++count;
 }
 return L;
}
inline double FeatureHeight(const Feature& f,double x,double y){
 if(!f.Valid)return 0.;
 const double dx=x-f.X,dy=y-f.Y,u=(dx*f.DX+dy*f.DY)/f.Along,v=(-dx*f.DY+dy*f.DX)/f.Across;
 if(std::abs(u)>1.75||std::abs(v)>1.75)return 0.;
 switch(f.Kind){
 case 1: // narrow elliptical downhill drain and adjacent depositional shoulder.
  return -f.Cut*Kernel(u,v/.48)+f.Rise*.52*Kernel(u-.36,(v-.57)/.57)+f.Rise*.39*Kernel(u-.25,(v+.59)/.55);
 case 2: // rooted forest mound and asymmetric downslope hollow.
  return f.Rise*Kernel(u+.20,v/.88)-f.Cut*.76*Kernel((u-.64)/.79,(v+.18)/.76);
 case 3: // broad rock shoulder (retain old exposed steep faces).
  return f.Rise*.86*Kernel((u+.18)/.83,v/1.10)-f.Cut*.51*Kernel((u-.66)/.77,(v-.24)/.79);
 default: // open rolling cross-slope convexity and broad swale.
  return f.Rise*Kernel((u+.27)/.91,v)-f.Cut*.88*Kernel((u-.56)/.86,(v+.30)/.86);
 }
}
inline double At(const Lattice& L,double x,double y){
 const int gx=int(std::floor(x/L.Pitch)),gy=int(std::floor(y/L.Pitch));double d=0.;
 for(int j=gy-3;j<=gy+3;++j)for(int i=gx-3;i<=gx+3;++i){if(i<L.Lo||i>L.Hi||j<L.Lo||j>L.Hi)continue;d+=FeatureHeight(L.Features[std::size_t(j-L.Lo)*L.Side+std::size_t(i-L.Lo)],x,y);}
 return d;
}
template<class RouteFade> bool Apply(AdaptiveMesh& mesh,std::uint64_t seed,const RouteFade& route,Stats& Out){
 const auto& V=mesh.Vertices();const auto& I=mesh.Indices();if(V.empty()||I.empty()||I.size()%3)return false;
 constexpr bool HumanScale=requires{route.HumanScaleDisplacement(0.,0.,0.);};
 Stats S;Lattice broad,medium,foot;
 if constexpr(!HumanScale){
  broad=BuildLattice(mesh,seed^0x2c3181ull,11.5,0,route,S.Broad);
  medium=BuildLattice(mesh,seed^0x2c3182ull,3.8,1,route,S.Medium);
  foot=BuildLattice(mesh,seed^0x2c3183ull,1.8,2,route,S.Foot);
  if(!S.Broad||!S.Medium||!S.Foot)return false;
 }
 constexpr double Bin=8.;using Key=std::pair<int,int>;std::map<Key,std::vector<Segment>> Shore;
 const auto Cell=[](double x,double y){return Key{int(std::floor(x/Bin)),int(std::floor(y/Bin))};};
 const auto Grade=[&](unsigned a,unsigned b,unsigned c,double za,double zb,double zc){
  const double bx=mesh.X(V[b])-mesh.X(V[a]),by=mesh.Y(V[b])-mesh.Y(V[a]),cx=mesh.X(V[c])-mesh.X(V[a]),cy=mesh.Y(V[c])-mesh.Y(V[a]),D=bx*cy-by*cx;
  return std::array<double,2>{((zb-za)*cy-(zc-za)*by)/D,(bx*(zc-za)-cx*(zb-za))/D};
 };
 std::vector<unsigned char> wet(V.size()),lock(V.size());
 for(std::size_t k=0;k<I.size();k+=3){
  const std::array<unsigned,3> ids={I[k],I[k+1],I[k+2]};bool anyWet=false,anyDry=false,protect=false;double h[3];
  for(unsigned j=0;j<3;++j){const auto& q=V[ids[j]];h[j]=double(q.WaterM)-q.HeightM;anyWet|=h[j]>0.;anyDry|=h[j]<=0.;protect|=q.Channel||h[j]>=-.025;}
  if(protect)for(const auto id:ids)wet[id]=1;
  auto G=Grade(ids[0],ids[1],ids[2],V[ids[0]].HeightM,V[ids[1]].HeightM,V[ids[2]].HeightM);if(protect||std::hypot(G[0],G[1])>.60){++S.ProtectedFaces;for(const auto id:ids)lock[id]=1;}
  if(!anyWet||!anyDry)continue;
  std::array<XY,3> p{};unsigned n=0;
  for(unsigned j=0;j<3;++j){const unsigned b=(j+1)%3;if((h[j]>0.)==(h[b]>0.))continue;const auto& aV=V[ids[j]];const auto& bV=V[ids[b]];const double t=h[j]/(h[j]-h[b]);const XY x{std::lerp(mesh.X(aV),mesh.X(bV),t),std::lerp(mesh.Y(aV),mesh.Y(bV),t)};
   if(n&&std::hypot(p[n-1].X-x.X,p[n-1].Y-x.Y)<1.e-10)continue;if(n>=p.size())return false;p[n++]=x;}
  if(n!=2||Distance(p[0],p[1],p[1])<1.e-10)continue;
  const Segment z{p[0],p[1]};const auto a=Cell(std::min(z.A.X,z.B.X),std::min(z.A.Y,z.B.Y)),b=Cell(std::max(z.A.X,z.B.X),std::max(z.A.Y,z.B.Y));
  for(int y=a.second;y<=b.second;++y)for(int x=a.first;x<=b.first;++x)Shore[{x,y}].push_back(z);++S.ShoreSegments;
 }
 // One extra triangle halo around every protected wet vertex conserves even
 // its actual terrain shading-normal accumulator, not just the water surface.
 for(std::size_t k=0;k<I.size();k+=3)if(wet[I[k]]||wet[I[k+1]]||wet[I[k+2]])for(unsigned j=0;j<3;++j)lock[I[k+j]]=1;
 if(!S.ShoreSegments)return false;
 std::vector<double> d(V.size());
 for(std::size_t k=0;k<V.size();++k){const auto& q=V[k];if(lock[k]||q.NZ<=0.)continue;const double x=mesh.X(q),y=mesh.Y(q),clear=double(q.HeightM)-q.WaterM;
  const double grade=std::hypot(q.NX,q.NY)/q.NZ;if(grade>.59||clear<.09)continue;
  const double routeWeight=std::clamp(route(x,y),0.,1.),wetFade=Smooth(.09,.75,clear);
  const double exposure=1.-.55*Smooth(.40,.60,grade);
  double design=0.;
  if constexpr(!HumanScale){
  const double b=At(broad,x,y),m=At(medium,x,y),f=At(foot,x,y);
  design=exposure*(b+.78*m+.70*f)*routeWeight*wetFade;
  // True clipped-water line distance, not authored channel center. Low
  // terrace toe, small eroded swale, broad back-bank shoulder. Alongshore
  // amplitude varies over long physically related source intervals.
  if(clear<8.&&q.DrainageM<24.){
   const auto cell=Cell(x,y);double dist=15.;
   for(int j=-2;j<=2;++j)for(int i=-2;i<=2;++i){const auto it=Shore.find({cell.first+i,cell.second+j});if(it==Shore.end())continue;
    for(const auto& e:it->second)dist=std::min(dist,Distance({x,y},e.A,e.B));}
   if(dist>.62&&dist<14.){
    const double amp=.65+.35*(.5+.5*Noise(seed,x,y,11.5,0x2c3184ull));
    const auto Band=[&](double center,double width){const double t=(dist-center)/width;if(std::abs(t)>=1.)return 0.;return std::pow(1.-t*t,2.);};
    const double bank=(.42*Band(2.4,1.9)-.28*Band(4.6,2.0)+.78*Band(8.1,4.2))*amp*Smooth(.62,1.25,dist)*wetFade*exposure;
    design+=bank*routeWeight;if(std::abs(bank)>.025)++S.ShoreVertices;
   }
  }
  if constexpr(requires{route.BankResidual(x,y,double(q.HeightM));}){
   const double local=route.BankLocal(x,y);
   // Source-conditioned erosion/deposition: preserve the true dry terrace
   // phase and strengthen its own local relief instead of flattening it.
   const double residual=route.BankResidual(x,y,q.HeightM);
   const double terrace=std::clamp(1.65*residual,-.55,.76)*wetFade*exposure;
   const double grove=route.GroveLocal(x,y);
   // Existing forest soil convexities/hollows receive corresponding physical
   // deposition/erosion in rootable terrain, without changing protected walk.
   const double forestRole=.5+.5*Smooth(.18,.60,q.Canopy);
   const double duff=std::clamp(2.15*route.GroveResidual(x,y,q.HeightM),-.56,.82)*forestRole*routeWeight*wetFade*exposure;
   const double field=route.FieldLocal(x,y);
   const double openRole=.55+.45*(1.-Smooth(.30,.68,q.Canopy));
   const double meadow=std::clamp(2.15*route.FieldResidual(x,y,q.HeightM),-.56,.82)*openRole*routeWeight*wetFade*exposure;
   design=std::lerp(std::lerp(std::lerp(design,meadow,field*.90),duff,grove*.88),terrace,local);
  }
  }
  // Optional experiment replaces (rather than stacks) this pass's macro proposal.
  // The common exact wet locks, route grade envelope and mesh audit remain authoritative.
  if constexpr(HumanScale)
      design=route.HumanScaleDisplacement(x,y,double(q.HeightM))*routeWeight*wetFade*exposure*
          double(q.DrainageM>=12.&&clear>=1.&&grade<=.44&&q.Rock<.62);
  if constexpr(requires{route.VertexWeight(q);})design*=route.VertexWeight(q);
  d[k]=std::clamp(design,std::max(-MaxCut,.04-clear),MaxRaise);
 }
 // Exact conservative face-gradient envelope. The prior local heuristic
 // could leave a neighbor's gradient infeasible after finite sweeps. For
 // each real triangle, bound its edge deltas analytically using the face
 // determinant and opposite-edge lengths. Then solve a weighted distance
 // envelope by Dijkstra for positive and negative domains. No arbitrary
 // attenuation loop, no loss of grade guarantees; preserve zero boundaries.
 using Edge=std::pair<unsigned,double>;
 std::vector<std::vector<Edge>> Neighbors(V.size());
 std::vector<double> plus(V.size()),minus(V.size());
 for(std::size_t k=0;k<V.size();++k){plus[k]=std::max(0.,d[k]);minus[k]=std::max(0.,-d[k]);}
 for(std::size_t k=0;k<I.size();k+=3){
  const unsigned a=I[k],b=I[k+1],c=I[k+2];
  const double ax=mesh.X(V[a]),ay=mesh.Y(V[a]),bx=mesh.X(V[b]),by=mesh.Y(V[b]),cx=mesh.X(V[c]),cy=mesh.Y(V[c]);
  const double ab=std::hypot(bx-ax,by-ay),bc=std::hypot(cx-bx,cy-by),ca=std::hypot(ax-cx,ay-cy),det=std::abs((bx-ax)*(cy-ay)-(cx-ax)*(by-ay));
  if(std::min({ab,bc,ca,det})<=0.){S.Failure=1;Out=S;return false;}
  const auto G=Grade(a,b,c,V[a].HeightM,V[b].HeightM,V[c].HeightM);
  double ceiling=MaxFinalGrade;
  if constexpr(requires{route.GradeCeiling(ax,ay);})ceiling=std::min({ceiling,route.GradeCeiling(ax,ay),route.GradeCeiling(bx,by),route.GradeCeiling(cx,cy)});
  const double budget=std::max(0.,std::min(MaxAddedGrade-.002,ceiling-.002-std::hypot(G[0],G[1])));
  const auto Add=[&](unsigned u,unsigned v,double opposite){
   const double cap=budget*det/(2.*opposite);
   Neighbors[u].push_back({v,cap});Neighbors[v].push_back({u,cap});
   if(d[u]>0.&&d[v]<0.){plus[u]=std::min(plus[u],cap*.5);minus[v]=std::min(minus[v],cap*.5);}
   else if(d[v]>0.&&d[u]<0.){plus[v]=std::min(plus[v],cap*.5);minus[u]=std::min(minus[u],cap*.5);}
  };
  Add(a,b,std::max(bc,ca));Add(b,c,std::max(ab,ca));Add(c,a,std::max(ab,bc));
 }
 const auto Envelope=[&](std::vector<double>& magnitude){
  using Node=std::pair<double,unsigned>;std::priority_queue<Node,std::vector<Node>,std::greater<Node>> Q;
  for(unsigned k=0;k<magnitude.size();++k)Q.emplace(magnitude[k],k);
  while(!Q.empty()){
   const auto [value,at]=Q.top();Q.pop();if(value!=magnitude[at])continue;
   for(const auto& [to,cap]:Neighbors[at]){const double bound=value+cap;if(bound<magnitude[to]){magnitude[to]=bound;Q.emplace(bound,to);}}
  }
 };
 Envelope(plus);Envelope(minus);
 for(std::size_t k=0;k<V.size();++k)d[k]=plus[k]-minus[k];
 std::vector<std::vector<Edge>>().swap(Neighbors);
 std::vector<float> expected(V.size());
 for(std::size_t k=0;k<V.size();++k){const auto& q=V[k];if(lock[k]&&d[k]!=0.){S.Failure=2;Out=S;return false;}
  expected[k]=float(double(q.HeightM)+d[k]);d[k]=double(expected[k])-q.HeightM;
  if(d[k]!=0.&&double(expected[k])<=double(q.WaterM)+.025){S.Failure=3;Out=S;return false;}
  if(d[k]>MaxRaise+.00002||d[k]<-MaxCut-.00002){S.Failure=4;Out=S;return false;}
  S.Raised+=d[k]>.001;S.Lowered+=d[k]<-.001;S.Above10cm+=std::abs(d[k])>=.10;S.Above30cm+=std::abs(d[k])>=.30;S.AboveHalfM+=std::abs(d[k])>=.50;S.MaxRise=std::max(S.MaxRise,d[k]);S.MaxDepth=std::max(S.MaxDepth,-d[k]);S.Rms+=d[k]*d[k];}
 for(std::size_t k=0;k<I.size();k+=3){const auto a=I[k],b=I[k+1],c=I[k+2];if(d[a]==0.&&d[b]==0.&&d[c]==0.)continue;
  const auto G=Grade(a,b,c,V[a].HeightM,V[b].HeightM,V[c].HeightM),D=Grade(a,b,c,d[a],d[b],d[c]);const double add=std::hypot(D[0],D[1]),final=std::hypot(G[0]+D[0],G[1]+D[1]);
  S.AddedGrade=std::max(S.AddedGrade,add);S.FinalGrade=std::max(S.FinalGrade,final);++S.ChangedFaces;}
 S.Rms=std::sqrt(S.Rms/double(V.size()));
 if(!S.Raised||!S.Lowered||S.AddedGrade>MaxAddedGrade+.0002||S.FinalGrade>MaxFinalGrade+.0002){S.Failure=5;Out=S;return false;}
 const auto water=BuildWaterMesh(mesh,true);
 if(!mesh.ApplyContinuousDryValley([&](const AdaptiveVertex& q){return double(expected[std::size_t(&q-V.data())]);},[](const AdaptiveVertex&){return 1.;})){S.Failure=6;Out=S;return false;}
 for(std::size_t k=0;k<V.size();++k)if(V[k].HeightM!=expected[k]){S.Failure=7;Out=S;return false;}
 if(!ShoreBankMorphology::SameWet(water,BuildWaterMesh(mesh,true))){S.Failure=8;Out=S;return false;}
 Out=S;return true;
}
}
