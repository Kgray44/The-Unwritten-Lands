#pragma once
// Supplemental owner-acquired asset integration contract. No vendor source
// packages are published or admitted until independent actual proof exists.
#include "StudioTerrain.h"
#include "StudioAdaptiveMesh.h"
#include <array>
#include <algorithm>
#include <cstdint>
#include <cmath>
#include <vector>
namespace WildwoodStudio::RiverSuccession {
enum class Habitat : unsigned { None,Headwater,FastReach,Rapids,QuietPool,InsideBar,OutsideBank,SeasonalBed,PondMargin,PlungeCandidate,OldDrainage };
enum class Family : unsigned { CoarseRock,Boulder,GravelMesh,GravelMaterial,RiparianTree,SmallPlant,DecayingStump,SupportingMaterial,ExampleScene,Count };
struct Context {
    bool Valid=false,FlowKnown=false,Channel=false,Wet=false,Pond=false;
    double X=0.,Y=0.,Height=0.,Slope=0.,Depth=0.,Drainage=0.,Moisture=0.,Canopy=0.,Rock=0.,Exposure=0.;
    double FlowAreaM2=0.,ChannelDistanceM=0.,WaterGrade=0.,SignedBend=0.,SignedBank=0.,FlowX=0.,FlowY=0.;
    std::size_t ChannelNode=NoReceiver;
};
inline double Unit01(double x){return std::clamp(x,0.,1.);}
inline double Ramp(double a,double b,double x){const auto t=Unit01((x-a)/(b-a));return t*t*(3.-2.*t);}
inline Context Read(const TerrainField& field,const AdaptiveMesh& mesh,double x,double y){
    Context c;const auto p=mesh.Query(x,y);const auto q=field.SurfaceSample(x,y);
    if(!p.Valid||!q.Valid||p.NZ<=.02||!std::isfinite(p.HeightM+p.DepthM+p.NX+p.NY+p.NZ+q.FlowAreaM2))return c;
    c.Valid=true;c.X=x;c.Y=y;c.Height=p.HeightM;c.Slope=std::hypot(p.NX,p.NY)/p.NZ;c.Depth=p.DepthM;c.Channel=p.Channel;c.Wet=p.Wet;c.Pond=q.Pond||q.MeshWaterSourceBasin!=NoReceiver;
    c.Drainage=p.DrainageM;c.Moisture=p.Moisture;c.Canopy=p.Canopy;c.Rock=p.Rock;c.Exposure=p.Exposure;c.FlowAreaM2=q.FlowAreaM2;
    const auto& nodes=field.Nodes();const auto n=field.Width();const auto& recipe=field.GetRecipe();if(!n||nodes.size()!=n*n)return c;
    const auto XY=[&](std::size_t k){return std::array<double,2>{double(k%n)*recipe.CellM-recipe.HalfExtentM,double(k/n)*recipe.CellM-recipe.HalfExtentM};};
    const auto actualChannel=[&](std::size_t k){return k<nodes.size()&&nodes[k].Channel&&nodes[k].Receiver!=NoReceiver&&nodes[k].Receiver<nodes.size()&&!nodes[k].Pond;};
    std::size_t best=NoReceiver;double distance=16.;
    // Water source node is authoritative where present. Else select nearby
    // actual routed channel (bounded 16m), never generate random flow vectors.
    const auto consider=[&](std::size_t k){if(!actualChannel(k))return;const auto a=XY(k);const double d=std::hypot(x-a[0],y-a[1]);if(d<distance||(d==distance&&k<best)){distance=d;best=k;}};
    consider(q.MeshWaterSourceNode);
    const int ci=int(std::floor((x+recipe.HalfExtentM)/recipe.CellM)),cj=int(std::floor((y+recipe.HalfExtentM)/recipe.CellM));const int radius=int(std::ceil(16./recipe.CellM));
    for(int j=std::max(0,cj-radius);j<=std::min(int(n)-1,cj+radius);++j)for(int i=std::max(0,ci-radius);i<=std::min(int(n)-1,ci+radius);++i)consider(std::size_t(j)*n+std::size_t(i));
    if(best==NoReceiver)return c;
    const auto a=XY(best),b=XY(nodes[best].Receiver);const double dx=b[0]-a[0],dy=b[1]-a[1],d=std::hypot(dx,dy);if(d<=0.)return c;
    c.FlowKnown=true;c.ChannelNode=best;c.ChannelDistanceM=distance;c.FlowX=dx/d;c.FlowY=dy/d;c.FlowAreaM2=std::max(c.FlowAreaM2,nodes[best].FlowAreaM2);
    // Stage gradient is a physical terrain-owner proxy for transport energy;
    // no unsupported velocity, discharge, turbulence or sediment solver claim.
    c.WaterGrade=std::max(0.,(nodes[best].MeshWaterStageM-nodes[nodes[best].Receiver].MeshWaterStageM)/d);
    c.SignedBank=c.FlowX*(y-a[1])-c.FlowY*(x-a[0]);
    const auto downstream=nodes[best].Receiver;
    if(actualChannel(downstream)){const auto e=XY(nodes[downstream].Receiver);const double ux=e[0]-b[0],uy=e[1]-b[1],len=std::hypot(ux,uy);if(len>0.)c.SignedBend=(c.FlowX*uy-c.FlowY*ux)/len;}
    return c;
}
inline Habitat Classify(const Context& c){
    if(!c.Valid||!std::isfinite(c.Slope+c.Depth+c.Drainage+c.WaterGrade+c.SignedBend+c.SignedBank+c.FlowAreaM2)||c.Depth<0.||c.Slope>1.35)return Habitat::None;
    if(c.Pond&&c.Drainage<=6.&&c.Slope<.45)return Habitat::PondMargin;
    if(!c.FlowKnown)return Habitat::None;
    if(c.Channel&&c.Wet){
        if(c.WaterGrade>.14&&c.Slope>.6)return Habitat::PlungeCandidate; // needs real waterfall-specific native witness
        if(c.WaterGrade>.075)return Habitat::Rapids;
        if(c.WaterGrade>.025)return c.FlowAreaM2<5000.?Habitat::Headwater:Habitat::FastReach;
        return Habitat::QuietPool;
    }
    if(!c.Wet&&c.Drainage<4.&&c.ChannelDistanceM<6.&&c.Slope<.35){
        if(std::abs(c.SignedBend)>.25&&std::abs(c.SignedBank)>.7)return c.SignedBend*c.SignedBank>0.?Habitat::InsideBar:Habitat::OutsideBank;
        return Habitat::SeasonalBed;
    }
    if(!c.Wet&&c.Drainage<12.&&c.Rock>.28&&c.Slope<.45&&c.Moisture>.30)return Habitat::OldDrainage;
    return Habitat::None;
}
struct Opportunity {double Boulder=0.,Coarse=0.,Gravel=0.,SmallPlant=0.,Tree=0.,Stump=0.;};
inline Opportunity Opportunities(const Context& c,double colony,double gap){
    Opportunity o;if(!std::isfinite(colony+gap)||colony<0.||colony>1.||gap<0.||gap>1.)return o;
    const double patch=Ramp(.25,.75,colony);const double damp=Ramp(.20,.75,c.Moisture),bare=1.-.70*gap;
    switch(Classify(c)){
        case Habitat::Headwater:o.Boulder=.40;o.Coarse=.75;o.Gravel=.28;break;
        case Habitat::FastReach:o.Boulder=.38;o.Coarse=.62;o.Gravel=.24;break;
        case Habitat::Rapids:o.Boulder=.68;o.Coarse=.75;o.Gravel=.18;break;
        case Habitat::PlungeCandidate:o.Boulder=.60;o.Coarse=.56;o.Gravel=.10;break;
        case Habitat::QuietPool:o.Boulder=.13;o.Coarse=.20;o.Gravel=.52;break;
        case Habitat::InsideBar:o.Boulder=.06;o.Coarse=.24;o.Gravel=.88;o.SmallPlant=.24*damp;break;
        case Habitat::OutsideBank:o.Boulder=.50;o.Coarse=.58;o.Gravel=.18;o.Tree=.18*damp;break;
        case Habitat::SeasonalBed:o.Boulder=.14;o.Coarse=.42;o.Gravel=.64;o.SmallPlant=.24*damp;break;
        case Habitat::PondMargin:o.Boulder=.22;o.Coarse=.34;o.Gravel=.47;o.SmallPlant=.56*damp;o.Tree=.32*damp;break;
        case Habitat::OldDrainage:o.Boulder=.07;o.Coarse=.30;o.Gravel=.20;o.SmallPlant=.29*damp;break;
        default:break;
    }
    o.Boulder*=patch*bare;o.Coarse*=patch*bare;o.Gravel*=patch*bare;
    if(c.Wet||c.Depth>.001||c.Slope>.40){o.SmallPlant=0.;o.Tree=0.;}
    else {o.SmallPlant*=patch;o.Tree*=patch;}
    // Scarce recognizable decayed scan belongs to genuinely damp, shaded old
    // forest, not every stream margin or random replacement for a live tree.
    if(c.Valid&&!c.Wet&&!c.Channel&&c.Depth<=.001&&c.Slope<=.45&&c.Drainage>1.4)
        o.Stump=.70*Ramp(.45,.78,c.Moisture)*Ramp(.45,.85,c.Canopy)*(1.-Ramp(.35,.75,c.Exposure))*Ramp(.35,.8,colony);
    return o;
}
struct NativeAdmission {
    bool OwnerAcquired=false,ExactSourceDigest=false,LicenseRecorded=false,FreshNativeGraph=false,MeasuredGeometry=false,NativeSupport=false,CollisionQualified=false,HydraulicQualified=false,RootedWindQualified=false;
    constexpr bool Ready(Family f,bool wet)const{
        if(!OwnerAcquired||!ExactSourceDigest||!LicenseRecorded||!FreshNativeGraph)return false;
        if(f==Family::GravelMaterial||f==Family::SupportingMaterial||f==Family::ExampleScene)return false; // no mesh placement authority
        if(!MeasuredGeometry||!NativeSupport)return false;
        if((f==Family::Boulder||f==Family::CoarseRock||f==Family::DecayingStump)&&!CollisionQualified)return false;
        if(wet&&!HydraulicQualified)return false;
        if((f==Family::RiparianTree||f==Family::SmallPlant)&&!RootedWindQualified)return false;
        return true;
    }
};
// No stump source scale or footprint until actual imported geometry readback.
// Ground skirt sample points are the actual scan's lower boundary vertices,
// never an invented circular plane or arbitrary terrain deformation.
struct FloorPoint {double X=0.,Y=0.,Z=0.;};
struct StumpFit {bool Valid=false;double ZOffset=0.,MaximumMismatch=0.;};
template<class PhysicalSample> StumpFit MatchStumpSkirt(const std::vector<FloorPoint>& source,double x,double y,double yaw,double scale,const PhysicalSample& sample){
    StumpFit out;if(source.size()<12||source.size()>256||!std::isfinite(x+y+yaw+scale)||scale<.85||scale>1.15)return out;
    const double co=std::cos(yaw),si=std::sin(yaw);double lo=1.e9,hi=-1.e9;
    for(const auto& p:source){if(!std::isfinite(p.X+p.Y+p.Z))return out;const auto q=sample(x+scale*(co*p.X-si*p.Y),y+scale*(si*p.X+co*p.Y));if(!q.Valid||q.Wet||q.Channel||q.DepthM>.001)return out;
        const double target=q.HeightM-scale*p.Z;lo=std::min(lo,target);hi=std::max(hi,target);}
    // Scale is relative to an independently calibrated real-world source.
    // The distinctive captured slope is architecture, not flat texture. Keep
    // true rim seams <=2.5cm, or hold for a reviewed trimmed/blended derivative.
    if(hi-lo+.004>.025)return out;
    out.Valid=true;out.ZOffset=lo-.004;out.MaximumMismatch=hi-out.ZOffset;return out;
}
}
