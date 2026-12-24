#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include <limits>
#include <utility>
#include "../Verdant/LanternRules.h"
namespace WildwoodStudio::ForestArt
{
// Authored assembly grammar, separate from the original Wildwood generation.
// The query is in metres and returns the actual new physical terrain fields.
using Verdant::Lantern::Rules::Mix;
using Verdant::Lantern::Rules::Unit;
inline constexpr double TileM=16., PatchStepM=4.5, CanopyStepM=6.2, Pi=3.141592653589793;
inline constexpr unsigned TileBudget=320, CanopyBudget=12;
enum class Role:unsigned char { Spruce,Aspen,SpruceYoung,AspenYoung,Fern,Grass,Flower,Moss,Stone,Root,Deadwood,Stump,Cliff,Count };
enum class Assembly:unsigned char { Canopy,FernBed,Deadfall,Regrowth,RockRidge,EdgeMeadow,GroundMass };
enum class Contact:unsigned char { None,Rooted,Trunk,Obstacle };
struct Site
{
    bool Valid=false;double HeightM=0.,WaterDepthM=0.,NormalX=0.,NormalY=0.,NormalZ=1.,Slope=0.;
    double Moisture=0.,Exposure=0.,CanopyPotential=0.,FernPotential=0.,RockPotential=0.,DrainageDistanceM=0.;
    bool Channel=false,Wet=false;
};
template<class T> Site FromTerrain(const T& q)
{
    return {q.Valid,q.HeightM,q.WaterDepthM,q.NormalX,q.NormalY,q.NormalZ,q.Slope,q.Moisture,q.Exposure,q.CanopyPotential,q.FernPotential,q.RockPotential,q.DrainageDistanceM,q.Channel,q.Wet};
}
struct Placement
{
    std::uint64_t Id=0,AssemblyId=0; Assembly Group=Assembly::Canopy;Role Kind=Role::Fern;unsigned Variant=0;
    double X=0.,Y=0.,Z=0.,NX=0.,NY=0.,NZ=1.,Yaw=0.,Scale=1.,TargetLengthM=0.,HeelRadiusM=.12,EmbedM=0.;
    Contact Interaction=Contact::None;
    bool operator==(const Placement&)const=default;
};
// Measured native horizontal source extents (geometric mean of X/Y, metres).
// It is not a guessed foliage-area measurement; natural crown intergrowth is
// expected. No metrics means the portable plan selects unweighted variants.
struct ScanDimensions
{
    double WidthM=0.,DepthM=0.,HeightM=0.;
    bool Valid()const{return std::isfinite(WidthM+DepthM+HeightM)&&WidthM>0.&&DepthM>0.&&HeightM>0.;}
};
struct CrownMetrics
{
    std::array<double,3> SpruceWidthM{},AspenWidthM{};
    std::array<std::array<ScanDimensions,17>,unsigned(Role::Count)> Scans{};
    const ScanDimensions* Scan(Role kind,unsigned variant)const
    {
        const unsigned k=unsigned(kind);
        if(k>=Scans.size()||variant>=Scans[k].size()||!Scans[k][variant].Valid())return nullptr;
        return &Scans[k][variant];
    }
    bool Valid()const
    {
        for(double w:SpruceWidthM)if(!std::isfinite(w)||w<=0.)return false;
        for(double w:AspenWidthM)if(!std::isfinite(w)||w<=0.)return false;
        return true;
    }
};
inline double CanopyAdmission(const Site& s)
{
    const double river=std::clamp((s.DrainageDistanceM-1.9)/4.5,0.,1.);
    const double t=std::clamp((s.CanopyPotential-.10)/.58,0.,1.);
    const double closed=t*t*(3.-2.*t);
    return (.025+.95*closed)*(.42+.58*river);
}
inline unsigned CrownVariant(Role role,std::uint64_t key,const Site& site,double scale,const CrownMetrics* metrics)
{
    if(!metrics||!metrics->Valid()||(role!=Role::Spruce&&role!=Role::Aspen))return unsigned(key%3u);
    const auto& widths=role==Role::Spruce?metrics->SpruceWidthM:metrics->AspenWidthM;
    const double target=4.4+2.7*site.CanopyPotential;
    std::array<double,3> weight{};double sum=0.;
    for(unsigned i=0;i<3u;++i){const double d=(widths[i]*scale-target)/std::max(1.,target);weight[i]=.24+1./(.35+4.*d*d);sum+=weight[i];}
    double choice=Unit(key^0x875bull)*sum;for(unsigned i=0;i<3u;++i){choice-=weight[i];if(choice<=0.)return i;}return 2u;
}
struct TilePlan
{
    int X=0,Y=0;std::vector<Placement> Items;unsigned RootCells=0,AcceptedAssemblies=0,RejectedHabitat=0,RejectedClearance=0,RejectedSuperseded=0,Truncated=0;
};
struct NoExtraClearance {bool operator()(const Placement&)const{return true;}};
constexpr std::uint64_t Key(int x,int y,std::uint64_t seed,std::uint64_t salt)
{return Mix((std::uint64_t(std::uint32_t(x))<<32)^std::uint32_t(y)^Mix(seed^salt));}
constexpr double Smooth(double x){return x*x*(3.-2.*x);}
inline double Region(double x,double y,double step,std::uint64_t seed,std::uint64_t salt)
{
    const int i=int(std::floor(x/step)),j=int(std::floor(y/step));const double u=Smooth(x/step-i),v=Smooth(y/step-j);
    return std::lerp(std::lerp(Unit(Key(i,j,seed,salt)),Unit(Key(i+1,j,seed,salt)),u),std::lerp(Unit(Key(i,j+1,seed,salt)),Unit(Key(i+1,j+1,seed,salt)),u),v);
}
inline bool Safe(const Site& s,double slope,double channelGap)
{
    const double n=s.NormalX*s.NormalX+s.NormalY*s.NormalY+s.NormalZ*s.NormalZ;
    return s.Valid&&std::isfinite(s.HeightM+s.WaterDepthM+s.Slope+s.DrainageDistanceM+s.Moisture+s.Exposure+s.CanopyPotential+s.FernPotential+s.RockPotential+n)&&
        s.WaterDepthM>=0.&&s.WaterDepthM<.05&&!s.Channel&&s.DrainageDistanceM>=channelGap&&s.Slope>=0.&&s.Slope<=slope&&n>.98&&n<1.02&&s.NormalZ>.5&&
        s.Moisture>=0.&&s.Moisture<=1.&&s.Exposure>=0.&&s.Exposure<=1.&&s.CanopyPotential>=0.&&s.CanopyPotential<=1.&&s.FernPotential>=0.&&s.FernPotential<=1.&&s.RockPotential>=0.&&s.RockPotential<=1.;
}
constexpr bool Mature(Role k){return k==Role::Spruce||k==Role::Aspen;}
constexpr bool Young(Role k){return k==Role::SpruceYoung||k==Role::AspenYoung;}
constexpr bool Rooted(Role k){return k==Role::Fern||k==Role::Grass||k==Role::Flower;}
constexpr unsigned Variants(Role k){switch(k){case Role::Spruce:case Role::Aspen:return 3;case Role::SpruceYoung:case Role::AspenYoung:return 1;case Role::Fern:return 4;case Role::Grass:return 17;case Role::Flower:return 5;case Role::Moss:return 6;case Role::Root:return 2;case Role::Stone:case Role::Deadwood:case Role::Stump:case Role::Cliff:return 1;default:return 0;}}
constexpr unsigned Variant(Role k,std::uint64_t seed,bool interior)
{
    if(k==Role::Fern){constexpr unsigned large[]={1,2},small[]={0,3};return interior?large[seed%2]:small[seed%2];}
    if(k==Role::Grass){constexpr unsigned tall[]={0,1,2,8,9,10};constexpr unsigned fringe[]={3,4,5,6,7,11,12,13,14,15,16};return interior?tall[seed%6]:fringe[seed%11];}
    return unsigned(seed%std::max(1u,Variants(k)));
}
struct Child {Role Kind;double X,Y,Scale,Target,Heel,Embed;Contact How;bool Interior;};
// Hand-composed relative relationships, not a randomized independent asset list.
// A deadfall has a long log axis, moss near its damp edge, roots, and smaller
// companion ferns. The fern bed has larger interior fans, smaller leading
// leaves, and a broken fringe. Roaming through a patch reveals actual layers.
inline constexpr Child FernBed[]={
    {Role::Fern,-.55,-.30,1.13,0,.19,.01,Contact::Rooted,true},{Role::Fern,.21,-.63,1.05,0,.19,.01,Contact::Rooted,true},
    {Role::Fern,.62,.08,1.10,0,.19,.01,Contact::Rooted,true},{Role::Fern,-.02,.45,1.18,0,.19,.01,Contact::Rooted,true},
    {Role::Fern,-1.04,.48,.85,0,.16,.01,Contact::Rooted,false},{Role::Fern,.98,.53,.96,0,.16,.01,Contact::Rooted,false},
    {Role::Fern,.78,-.91,.93,0,.16,.01,Contact::Rooted,false},{Role::Grass,-.76,-1.00,.95,0,.13,.01,Contact::Rooted,true},
    {Role::Grass,1.34,-.25,.84,0,.11,.01,Contact::Rooted,false},{Role::Grass,-1.21,-.17,.83,0,.11,.01,Contact::Rooted,false},
    {Role::Moss,.12,1.02,1.,.46,.22,.04,Contact::None,true},{Role::Stone,-.37,-1.39,1.,.24,.14,.04,Contact::None,false}};
inline constexpr Child Deadfall[]={
    {Role::Deadwood,0,0,1.,2.8,1.28,.13,Contact::Obstacle,true},{Role::Stump,-1.65,.32,1.,.58,.28,.09,Contact::Obstacle,true},
    {Role::Root,-1.52,-.45,1.,1.22,.43,.08,Contact::None,true},{Role::Moss,-.55,-.50,1.,.58,.27,.06,Contact::None,true},
    {Role::Moss,.62,.49,1.,.47,.23,.06,Contact::None,true},{Role::Moss,1.20,-.42,1.,.35,.18,.05,Contact::None,true},
    {Role::Fern,-.73,.92,1.10,0,.18,.01,Contact::Rooted,true},{Role::Fern,.41,.95,1.14,0,.19,.01,Contact::Rooted,true},
    {Role::Fern,.56,-.87,1.08,0,.19,.01,Contact::Rooted,true},{Role::Fern,-1.21,-.93,.86,0,.16,.01,Contact::Rooted,false},
    {Role::Fern,1.55,.87,.87,0,.16,.01,Contact::Rooted,false},{Role::Grass,1.78,-.65,.89,0,.13,.01,Contact::Rooted,true},
    {Role::Grass,-1.82,.91,.78,0,.11,.01,Contact::Rooted,false},{Role::Stone,1.48,-1.14,1.,.27,.14,.05,Contact::None,false}};
inline constexpr Child Regrowth[]={
    {Role::AspenYoung,-.72,-.46,.94,0,.35,.02,Contact::Trunk,true},{Role::SpruceYoung,.59,.38,.90,0,.35,.02,Contact::Trunk,true},
    {Role::AspenYoung,.92,-.85,.77,0,.25,.02,Contact::Trunk,false},{Role::Fern,-.25,.08,1.06,0,.19,.01,Contact::Rooted,true},
    {Role::Fern,-.83,.57,.93,0,.17,.01,Contact::Rooted,false},{Role::Fern,.66,-.24,.94,0,.16,.01,Contact::Rooted,false},
    {Role::Grass,-1.30,-.77,.93,0,.12,.01,Contact::Rooted,true},{Role::Grass,.73,1.02,.90,0,.12,.01,Contact::Rooted,true},
    {Role::Grass,1.24,.29,.83,0,.12,.01,Contact::Rooted,false},{Role::Grass,-.55,1.12,.87,0,.12,.01,Contact::Rooted,false},
    {Role::Moss,-.06,-1.20,1.,.35,.20,.03,Contact::None,false},{Role::Root,.25,.55,1.,.68,.27,.04,Contact::None,false}};
inline constexpr Child RockRidge[]={
    {Role::Stone,-.23,.11,1.,1.45,.60,.23,Contact::Obstacle,true},{Role::Stone,.72,.31,1.,.98,.43,.17,Contact::Obstacle,true},
    {Role::Stone,-.77,-.55,1.,.74,.36,.15,Contact::Obstacle,true},{Role::Moss,-.30,.84,1.,.56,.26,.08,Contact::None,true},
    {Role::Moss,.84,-.49,1.,.49,.23,.07,Contact::None,true},{Role::Root,-1.18,.16,1.,.85,.33,.07,Contact::None,true},
    {Role::Fern,.12,-.86,1.06,0,.18,.01,Contact::Rooted,true},{Role::Fern,-1.22,-.83,.90,0,.16,.01,Contact::Rooted,false},
    {Role::Grass,.65,.96,.94,0,.13,.01,Contact::Rooted,true},{Role::Grass,1.32,-.13,.88,0,.13,.01,Contact::Rooted,false},
    {Role::Stone,-1.15,1.,1.,.26,.13,.04,Contact::None,false},{Role::Stone,1.28,.94,1.,.24,.13,.04,Contact::None,false}};
inline constexpr Child EdgeMeadow[]={
    {Role::Grass,-.51,-.26,1.10,0,.14,.01,Contact::Rooted,true},{Role::Grass,.18,-.51,1.10,0,.14,.01,Contact::Rooted,true},
    {Role::Grass,.50,.11,1.06,0,.14,.01,Contact::Rooted,true},{Role::Grass,-.25,.49,1.04,0,.14,.01,Contact::Rooted,true},
    {Role::Grass,-.98,.12,.88,0,.12,.01,Contact::Rooted,false},{Role::Grass,.88,.53,.90,0,.12,.01,Contact::Rooted,false},
    {Role::Grass,.75,-.91,.76,0,.11,.01,Contact::Rooted,false},{Role::Flower,-.74,-.69,1.,0,.10,.01,Contact::Rooted,false},
    {Role::Flower,.10,.91,.92,0,.10,.01,Contact::Rooted,false},{Role::Fern,-1.18,.79,.82,0,.16,.01,Contact::Rooted,false}};
struct Choice {Assembly Group;double Weight;};
inline Choice Choose(const Site& s,double patch,double roll)
{
    const double shade=std::clamp(s.CanopyPotential*(1.-.40*s.Exposure),0.,1.);
    const std::array<Choice,5> weights={{{Assembly::FernBed,.18+.95*s.FernPotential*shade}, {Assembly::Deadfall,.08+.38*shade*s.Moisture},
        {Assembly::Regrowth,.08+.44*s.CanopyPotential*(.25+.75*s.Exposure)}, {Assembly::RockRidge,.05+.66*s.RockPotential}, {Assembly::EdgeMeadow,.07+.85*s.Exposure*(1.-.60*shade)}}};
    double total=0.;for(auto w:weights)total+=w.Weight;
    const double admit=std::clamp((.24+.63*patch)*(.49+.61*std::max({s.FernPotential,s.CanopyPotential,s.Exposure,s.RockPotential})),0.,.92);
    double pick=total*roll;for(auto w:weights){pick-=w.Weight;if(pick<=0.)return {w.Group,admit};}return {Assembly::EdgeMeadow,admit};
}
inline double Gap(Role a,Role b,Contact ca,Contact cb,double ra,double rb)
{
    if(Mature(a)||Mature(b))return (Mature(a)&&Mature(b))?std::max(4.4,ra+rb):.46+(Mature(a)?rb:ra);
    if(ca==Contact::Obstacle&&cb==Contact::Obstacle)return .85*(ra+rb);
    if(ca==Contact::Obstacle||cb==Contact::Obstacle)return .65*(ra+rb);
    return .68*(ra+rb);
}
inline bool Owns(const Placement& a,int tx,int ty)
{return int(std::floor(a.X/TileM))==tx&&int(std::floor(a.Y/TileM))==ty;}
inline constexpr double GroundMassStepM=1.05;
inline double MassHabitat(const Site& s,double patch,double local)
{
    // Regionally continuous colonies, broken by natural exposure/rock or dry
    // areas. A low broad field controls bed size; fine detail controls edges.
    const double shade=s.CanopyPotential*(1.-.45*s.Exposure);
    const double fertility=std::clamp(.24+.50*s.Moisture+.22*s.FernPotential+.20*shade-.20*s.RockPotential,0.,1.);
    const double edge=std::clamp((patch-.19+.24*(fertility-.5))/.45,0.,1.);
    return std::clamp((.10+.88*Smooth(edge))*(.48+.52*fertility)*(.78+.22*local),0.,.95);
}
inline Placement MassPlant(std::uint64_t key,std::uint64_t parent,double x,double y,const Site& h,double local,const CrownMetrics* metrics)
{
    const double shade=h.CanopyPotential*(1.-.45*h.Exposure);
    const double fern=std::clamp(.18+.49*h.FernPotential+.33*h.Moisture+.20*shade-.22*h.Exposure,.08,.84);
    const double choose=Unit(key^0x5a21ull);
    const Role role=choose<fern?Role::Fern:(choose>.92&&h.Moisture>.57?Role::Moss:(choose>.88&&h.Exposure>.55?Role::Flower:Role::Grass));
    const bool interior=local>.48&&Unit(key^0x8b63ull)>.24;
    unsigned variant=Variant(role,key,interior);
    // Authored scans remain uniformly scaled; tiny variants stay tiny and
    // larger native fronds can overlap optically while heel spacing remains safe.
    const double size=Unit(key^0x7b1ull);
    const double target=role==Role::Fern?(interior?1.0+.42*size:.54+.29*size):role==Role::Grass?(interior?.60+.35*size:.32+.23*size):role==Role::Moss?.32+.30*size:.26+.16*size;
    // Within the appropriate authored large/small family, favour variants
    // closest to the physical target at native size. Unlike a silhouette
    // substitution, all eligible parents remain in the weighted choice.
    if(metrics&&(role==Role::Fern||role==Role::Grass))
    {
        std::array<double,17> weights{};double sum=0.;
        for(unsigned v=0;v<Variants(role);++v)
        {
            const bool large=role==Role::Fern?(v==1||v==2):(v<3||(v>=8&&v<=10));
            const auto* dims=metrics->Scan(role,v);if(large!=interior||!dims)continue;
            const double ratio=std::log(std::max({dims->WidthM,dims->DepthM,dims->HeightM})/target);
            weights[v]=.18+1./(.24+ratio*ratio*3.);sum+=weights[v];
        }
        if(sum>0.){double choice=Unit(key^0x886b1ull)*sum;for(unsigned v=0;v<Variants(role);++v){choice-=weights[v];if(weights[v]>0.&&choice<=0.){variant=v;break;}}}
    }
    const auto* d=metrics?metrics->Scan(role,variant):nullptr;
    const double maxDim=d?std::max({d->WidthM,d->DepthM,d->HeightM}):target;
    const double naturalScale=std::clamp(target/maxDim,.76,1.65);
    const double footprint=d?.5*std::hypot(d->WidthM,d->DepthM)*naturalScale:.5*target;
    const double heel=role==Role::Fern?.12:role==Role::Moss?.13:.09;
    // Keep roots at physically queried heights; extra low vegetation has no
    // blocking collider. Conservative heel plus edge gap protects wet channels.
    return {Mix(key^0x629eull),parent,Assembly::GroundMass,role,variant,x,y,h.HeightM-.01,h.NormalX,h.NormalY,h.NormalZ,
        2.*Pi*Unit(key^0x1cd3ull),naturalScale,0.,std::max(heel,.25*footprint),.01,Rooted(role)?Contact::Rooted:Contact::None};
}
struct GroundCoverage
{
    unsigned Dry=0,Rooted=0,Any=0,Overlap=0,Unknown=0;
    double RootedFraction()const{return Dry?double(Rooted)/Dry:0.;}
    double AnyFraction()const{return Dry?double(Any)/Dry:0.;}
};
// Project the actual uniformly-scaled source mesh bounding ellipse. This is
// a geometric occupation envelope, not blade opacity or photographic cover.
// Region halo items should be included for edge-complete measurement.
template<class Sampler> GroundCoverage MeasureGroundCoverage(double minX,double minY,double extent,const std::vector<Placement>& items,const CrownMetrics& metrics,const Sampler& sample,double resolution=.5)
{
    GroundCoverage out;
    struct Footprint{double X,Y,RX,RY,Ux,Uy,Vx,Vy,InvDet;bool Rooted;};std::vector<Footprint> marks;
    for(const auto& p:items)
    {
        if(Mature(p.Kind)||Young(p.Kind))continue;
        const auto* d=metrics.Scan(p.Kind,p.Variant);if(!d){++out.Unknown;continue;}
        const double scale=p.TargetLengthM>0.?std::min(2.,p.TargetLengthM/std::max({d->WidthM,d->DepthM,d->HeightM})):p.Scale;
        const double rx=.5*d->WidthM*scale,ry=.5*d->DepthM*scale;
        if(p.X+std::max(rx,ry)<minX||p.X-std::max(rx,ry)>minX+extent||p.Y+std::max(rx,ry)<minY||p.Y-std::max(rx,ry)>minY+extent)continue;
        // Exact horizontal projection of the tangent ellipse given the same
        // Z-normal/X-heading convention as native MakeFromZX; elevation
        // and foliage opacity are deliberately not part of this metric.
        const double co=std::cos(p.Yaw),si=std::sin(p.Yaw),dot=co*p.NX+si*p.NY;
        const double ax=co-dot*p.NX,ay=si-dot*p.NY,az=-dot*p.NZ;
        const double length=std::sqrt(ax*ax+ay*ay+az*az);if(length<=1.e-8){++out.Unknown;continue;}
        const double ux=ax/length,uy=ay/length,uz=az/length;
        const double vx=p.NY*uz-p.NZ*uy,vy=p.NZ*ux-p.NX*uz;
        const double det=ux*vy-uy*vx;if(det<=1.e-8){++out.Unknown;continue;}
        marks.push_back({p.X,p.Y,rx,ry,ux,uy,vx,vy,1./det,Rooted(p.Kind)});
    }
    for(double y=minY+.5*resolution;y<minY+extent;y+=resolution)for(double x=minX+.5*resolution;x<minX+extent;x+=resolution)
    {
        const Site s=sample(x,y);if(!s.Valid||s.Wet||s.Channel||s.WaterDepthM>.001)continue;++out.Dry;
        bool root=false;unsigned hits=0;
        for(const auto& m:marks){const double dx=x-m.X,dy=y-m.Y;if(std::abs(dx)>std::max(m.RX,m.RY)||std::abs(dy)>std::max(m.RX,m.RY))continue;
            const double u=(dx*m.Vy-dy*m.Vx)*m.InvDet/m.RX,v=(dy*m.Ux-dx*m.Uy)*m.InvDet/m.RY;
            if(u*u+v*v<=1.){++hits;root|=m.Rooted;}}
        out.Rooted+=unsigned(root);out.Any+=unsigned(hits>0);out.Overlap+=unsigned(hits>1);
    }
    return out;
}
template<class Sampler,class Clear=NoExtraClearance> TilePlan PlanTile(std::uint64_t seed,int tx,int ty,const Sampler& sample,const Clear& clear={},const CrownMetrics* metrics=nullptr,bool denseGround=true)
{
    TilePlan plan;plan.X=tx;plan.Y=ty;
    std::vector<Placement> crowns,candidates;
    const double minX=tx*TileM,maxX=minX+TileM,minY=ty*TileM,maxY=minY+TileM;
    const auto apply=[&](Placement& p,const Site& h){p.Z=h.HeightM-p.EmbedM;p.NX=h.NormalX;p.NY=h.NormalY;p.NZ=h.NormalZ;};
    // Large-scale coherent species drift, not the original tree positions.
    // Mature source heights stay native with only occasional taller specimens.
    for(int j=int(std::floor((minY-7.)/CanopyStepM))-1;j<=int(std::floor((maxY+7.)/CanopyStepM))+1;++j)
      for(int i=int(std::floor((minX-7.)/CanopyStepM))-1;i<=int(std::floor((maxX+7.)/CanopyStepM))+1;++i)
      {
        const auto k=Key(i,j,seed,0xF023ull);const double x=(i+.5)*CanopyStepM+1.8*(Unit(k^0x1ull)-.5),y=(j+.5)*CanopyStepM+1.8*(Unit(k^0x2ull)-.5);
        if(x<minX-6.||x>maxX+6.||y<minY-6.||y>maxY+6.)continue;
        const Site s=sample(x,y);if(!Safe(s,.60,1.9)||Unit(k^0x3ull)>CanopyAdmission(s))continue;
        const double river=1.-std::clamp((s.DrainageDistanceM-2.)/10.,0.,1.);
        const double broad=std::clamp(.16+.44*s.Moisture+.30*Region(x,y,32.,seed,0xe28bull)-.20*s.Exposure+.18*river,.18,.84);
        const Role role=Unit(k^0x4ull)<broad?Role::Aspen:Role::Spruce;
        const double factor=Unit(k^0x5ull)>.95?1.12+.24*Unit(k^0x6ull):.90+.18*Unit(k^0x7ull);
        Placement p{Mix(k),k,Assembly::Canopy,role,CrownVariant(role,k,s,factor,metrics),x,y,0.,0.,0.,1.,2.*Pi*Unit(k^0x8ull),factor,0.,.60,.035,Contact::Trunk};
        apply(p,s);if(clear(p))crowns.push_back(p);
      }
    for(const auto& c:crowns)if(Owns(c,tx,ty)&&plan.Items.size()<CanopyBudget)plan.Items.push_back(c);
    // A root collar is an authored child of its actual tree, not a second
    // unrelated scatter point nor a collision envelope around the crown.
    for(const auto& c:crowns)
    {
        const auto s=sample(c.X,c.Y);
        if(Safe(s,.48,1.5)&&Unit(c.Id^0xaa613ull)<.42+.35*s.Moisture)
        {
            Placement r{Mix(c.Id^0x1563ull),c.AssemblyId,Assembly::Canopy,Role::Root,Variant(Role::Root,c.Id,true),c.X,c.Y,0.,0.,0.,1.,c.Yaw,1.,1.55,.45,.11,Contact::None};
            apply(r,s);if(clear(r))candidates.push_back(r);
        }
    }
    // Four metre parent lattice with deterministic jitter & landscape-level
    // weighting. Child points inherit parent orientation, scale and role.
    for(int j=int(std::floor((minY-7.)/PatchStepM))-1;j<=int(std::floor((maxY+7.)/PatchStepM))+1;++j)
      for(int i=int(std::floor((minX-7.)/PatchStepM))-1;i<=int(std::floor((maxX+7.)/PatchStepM))+1;++i)
      {
        const auto k=Key(i,j,seed,0xa774ull);const double x=(i+.5)*PatchStepM+1.4*(Unit(k^0x1ull)-.5),y=(j+.5)*PatchStepM+1.4*(Unit(k^0x2ull)-.5);
        if(x<minX-5.5||x>maxX+5.5||y<minY-5.5||y>maxY+5.5)continue;
        const Site s=sample(x,y);const double authoredYaw=2.*Pi*Unit(k^0x3ull),spread=.92+.30*Unit(k^0x4ull);
        const bool local=std::floor(x/TileM)==tx&&std::floor(y/TileM)==ty;if(local)++plan.RootCells;
        if(!Safe(s,.72,1.2)){if(local)++plan.RejectedHabitat;continue;}
        const auto group=Choose(s,Region(x,y,18.,seed,0x19a1ull),Unit(k^0x5ull));
        if(Unit(k^0x6ull)>=group.Weight){if(local)++plan.RejectedHabitat;continue;}
        if(local)++plan.AcceptedAssemblies;
        const double angular=(s.Slope>.22&&group.Group==Assembly::RockRidge)?std::atan2(s.NormalY,s.NormalX)+Pi*.5+.28*(Unit(k^0x19ull)-.5):
            (s.Slope>.26&&group.Group==Assembly::Deadfall)?std::atan2(s.NormalY,s.NormalX)+.70*(Unit(k^0x19ull)-.5):authoredYaw;
        const double co=std::cos(angular),si=std::sin(angular);
        const auto spawn=[&](const auto& children)
        {
            unsigned index=0;
            for(const Child& c:children)
            {
                const auto ck=Mix(k^Mix(++index));
                const double nx=x+spread*(co*c.X-si*c.Y)+.14*(Unit(ck^0x2ull)-.5),ny=y+spread*(si*c.X+co*c.Y)+.14*(Unit(ck^0x3ull)-.5);
                const auto h=sample(nx,ny);
                const bool Ledge=group.Group==Assembly::RockRidge&&index==1&&h.RockPotential>.65&&h.Slope>.34;
                const Role Kind=Ledge?Role::Cliff:c.Kind;
                const double slope=c.How==Contact::Obstacle?.53:Rooted(c.Kind)?.57:Young(c.Kind)?.48:.70;
                if(!Safe(h,slope,c.How==Contact::Obstacle?1.5:.9)){if(local)++plan.RejectedHabitat;continue;}
                Placement p{ck,k,group.Group,Kind,Variant(Kind,ck,c.Interior),nx,ny,0.,0.,0.,1.,angular+.42*(Unit(ck^0x4ull)-.5),c.Scale*(.92+.15*Unit(ck^0x5ull)),(Ledge?2.35:c.Target)*(.90+.18*Unit(ck^0x6ull)),Ledge?.95:c.Heel,Ledge?.36:c.Embed,c.How};
                apply(p,h);if(!clear(p)){if(local)++plan.RejectedClearance;continue;}
                bool blocked=false;for(const auto& t:crowns)if(std::hypot(p.X-t.X,p.Y-t.Y)<Gap(p.Kind,t.Kind,p.Interaction,t.Interaction,p.HeelRadiusM,t.HeelRadiusM)){blocked=true;break;}
                if(blocked){if(local)++plan.RejectedClearance;continue;}candidates.push_back(p);
            }
        };
        switch(group.Group){case Assembly::FernBed:spawn(FernBed);break;case Assembly::Deadfall:spawn(Deadfall);break;case Assembly::Regrowth:spawn(Regrowth);break;case Assembly::RockRidge:spawn(RockRidge);break;case Assembly::EdgeMeadow:spawn(EdgeMeadow);break;default:break;}
      }
    // A distinct, lower-priority ecologically coherent near-ground layer
    // fills the empty spaces around the original authored macro-assemblies.
    // No new collision obstacle; mature and original assembly IDs unchanged.
    if(denseGround)for(int j=int(std::floor((minY-2.)/GroundMassStepM));j<=int(std::floor((maxY+2.)/GroundMassStepM));++j)
      for(int i=int(std::floor((minX-2.)/GroundMassStepM));i<=int(std::floor((maxX+2.)/GroundMassStepM));++i)
      {
        const auto k=Key(i,j,seed,0x613abull);
        const double x=(i+.5)*GroundMassStepM+.54*(Unit(k^0x179ull)-.5),y=(j+.5)*GroundMassStepM+.54*(Unit(k^0x42ull)-.5);
        if(x<minX-1.8||x>maxX+1.8||y<minY-1.8||y>maxY+1.8)continue;
        const double warpX=2.1*(Region(x,y,15.,seed,0xb23aull)-.5),warpY=2.1*(Region(x,y,15.,seed,0x21a3ull)-.5);
        const double region=Region(x+warpX,y+warpY,8.5,seed,0x9231ull),local=Region(x,y,2.8,seed,0x18f7ull);
        const double roll=Unit(k^0x22b1ull);if(roll>.90)continue;
        const Site h=sample(x,y);
        if(!Safe(h,.57,1.4)||h.Wet||h.WaterDepthM>.001||roll>MassHabitat(h,region,local))continue;
        const auto parent=Key(int(std::floor((x+warpX)/4.5)),int(std::floor((y+warpY)/4.5)),seed,0x16dfull);
        Placement p=MassPlant(k,parent,x,y,h,local,metrics);
        if(!clear(p))continue;
        bool blocked=false;
        for(const auto& t:crowns)if(std::hypot(p.X-t.X,p.Y-t.Y)<Gap(p.Kind,t.Kind,p.Interaction,t.Interaction,p.HeelRadiusM,t.HeelRadiusM)){blocked=true;break;}
        if(!blocked)candidates.push_back(p);
      }
    // Pairwise priority suppression over a stable halo, not accepted-order
    // dependent. A neighbour with a higher immutable key reserves its heel.
    // This guarantees seam agreement even when tiles stream out of order.
    const auto rank=[](const Placement& p){return std::pair<unsigned,std::uint64_t>{p.Group==Assembly::GroundMass?3u:p.Interaction==Contact::Obstacle?0u:Young(p.Kind)?1u:2u,p.Id};};
    std::sort(candidates.begin(),candidates.end(),[&](const Placement& a,const Placement& b){return rank(a)<rank(b);});
    for(const auto& p:candidates)
    {
        if(!Owns(p,tx,ty))continue;bool blocked=false;
        for(const auto& higher:candidates)
        {
            if(rank(higher)>=rank(p))break;
            // Within one authored deadfall, moss/root companions may nest
            // into the log edge; distinct plant heels remain separated.
            if(p.AssemblyId==higher.AssemblyId&&p.Interaction==Contact::None&&higher.Interaction==Contact::Obstacle)continue;
            const double gap=Gap(p.Kind,higher.Kind,p.Interaction,higher.Interaction,p.HeelRadiusM,higher.HeelRadiusM);
            const double dx=p.X-higher.X,dy=p.Y-higher.Y;
            if(std::abs(dx)<gap&&std::abs(dy)<gap&&dx*dx+dy*dy<gap*gap){blocked=true;break;}
        }
        if(blocked){++plan.RejectedSuperseded;continue;}
        if(plan.Items.size()>=TileBudget){++plan.Truncated;continue;}
        plan.Items.push_back(p);
    }
    std::sort(plan.Items.begin(),plan.Items.end(),[](const Placement& a,const Placement& b){return a.Id<b.Id;});
    return plan;
}
}
