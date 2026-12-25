#pragma once
#include "ForestArt.h"
#include "StudioWindBudget.h"
#include <array>
#include <cmath>
#include <cstdint>
namespace WildwoodStudio::PveMidstoryPilot
{
// Separate opt-in *one stable existing Aspen slot* diagnostic. No procedural
// placement random stream, new tree ID, terrain edit, scale or collider edit.
// A future native owner must supply measured input; none is inferred from
// whole-tree height, a bone coordinate, or a visual screenshot.
inline constexpr double NativeWidthM=9.49954224,NativeDepthM=8.94614136,NativeHeightM=12.16997925;
inline constexpr double NativeRootOffsetM=-.01769531;
inline constexpr std::uint32_t RawBones=1564,CardinalPoses=8;
inline constexpr std::size_t TrunkSections=5;
struct PrivateApproval
{
    bool ClosureVerified=false,StandaloneWoodReviewed=false,NativeReady=false,PhysicalProfileReviewed=false,ExactPrivateSlotReviewed=false;
    std::uint64_t SlotId=0;int TileX=0,TileY=0;double RootX=0.,RootY=0.,RootZ=0.;
};
struct Section
{
    // Native wood-only cross-section, not including leaves, assembly AABB or
    // simulation-group radius. Explicit lower/upper radial distances from the
    // exact physical trunk axis, including measurement uncertainty.
    double HeightM=0.,MinBarkRadiusM=0.,MaxBarkRadiusM=0.,AxisErrorM=0.,UncertaintyM=0.;
    bool ActualWoodReadback=false;
};
struct NativeGeometry
{
    double WidthM=0.,DepthM=0.,HeightM=0.,RootOffsetM=0.;
    std::array<Section,TrunkSections> Wood{};
    bool ExactSource=false,AssemblyBoundsActual=false,RootProfileActual=false;
};
struct PhysicalSlot
{
    ForestArt::Placement Canonical{};
    ForestArt::Site Site{};
    double CanonicalCrownWidthM=0.,CanonicalCrownDepthM=0.,CanonicalHeightM=0.;
    double ColliderRadiusM=0.,ColliderHalfHeightM=0.;
    // Minimum distance to all actual adjacent trunks and canopy clearance
    // envelopes, measured from this same physical centre. No synthetic
    // sampled neighbours or missing tiles can supply these values.
    double CrownClearanceRadiusM=0.,ArrivalDistanceM=0.,SeatErrorM=0.;
    bool EntireHaloActual=false,CanonicalColliderActual=false,CanonicalSeatActual=false;
};
enum class Rejection : unsigned char { None,Approval,Identity,Pose,Habitat,MeasuredGeometry,Canopy,Root,Trunk,Budget };
struct Fit
{
    Rejection Why=Rejection::Approval;std::uint64_t StableId=0;double RootX=0.,RootY=0.,RootZ=0.,Yaw=0.,RenderScale=1.;
    bool Accepted()const{return Why==Rejection::None;}
};
inline bool Finite(double v){return std::isfinite(v);}
inline bool Near(double a,double b,double t){return Finite(a)&&Finite(b)&&std::abs(a-b)<=t;}
inline Fit ReviewOne(const PrivateApproval& a,const NativeGeometry& g,const PhysicalSlot& s,WindBudget::Cost cost)
{
    const auto Reject=[](Rejection r){Fit f;f.Why=r;return f;};
    const auto& p=s.Canonical;const auto& h=s.Site;
    if(!a.ClosureVerified||!a.StandaloneWoodReviewed||!a.NativeReady||!a.PhysicalProfileReviewed||!a.ExactPrivateSlotReviewed)return Reject(Rejection::Approval);
    if(!a.SlotId||p.Id!=a.SlotId||p.Kind!=ForestArt::Role::Aspen||p.Interaction!=ForestArt::Contact::Trunk||
       !Near(p.X,a.RootX,.000001)||!Near(p.Y,a.RootY,.000001)||!Near(p.Z+p.EmbedM,a.RootZ,.000001)||
       std::floor(p.X/ForestArt::TileM)!=a.TileX||std::floor(p.Y/ForestArt::TileM)!=a.TileY)return Reject(Rejection::Identity);
    if(!Finite(p.Yaw)||(!Finite(p.Scale)||p.Scale<=0.)||!s.CanonicalSeatActual||!s.CanonicalColliderActual||!s.EntireHaloActual||
       !Finite(s.SeatErrorM)||s.SeatErrorM<0.||s.SeatErrorM>.01)return Reject(Rejection::Pose);
    if(!h.Valid||h.Wet||h.Channel||!Finite(h.WaterDepthM)||h.WaterDepthM<0.||h.WaterDepthM>.001||
       !Finite(h.Slope)||h.Slope<0.||h.Slope>.25||!Finite(h.Moisture)||h.Moisture<.30||h.Moisture>.82||
       !Finite(h.Exposure)||h.Exposure<.25||h.Exposure>.80||!Finite(h.DrainageDistanceM)||h.DrainageDistanceM<3.||
       !Finite(s.ArrivalDistanceM)||s.ArrivalDistanceM<36.)return Reject(Rejection::Habitat);
    if(!g.ExactSource||!g.AssemblyBoundsActual||!g.RootProfileActual||
       !Near(g.WidthM,NativeWidthM,.002)||!Near(g.DepthM,NativeDepthM,.002)||!Near(g.HeightM,NativeHeightM,.002)||
       !Near(g.RootOffsetM,NativeRootOffsetM,.0001))return Reject(Rejection::MeasuredGeometry);
    // Do not fit the new crown to the old tree by stretching. Measured source
    // envelope must already fit inside the old envelope and actual halo.
    if(!Finite(s.CanonicalCrownWidthM)||!Finite(s.CanonicalCrownDepthM)||!Finite(s.CanonicalHeightM)||!Finite(s.CrownClearanceRadiusM)||
       g.WidthM>s.CanonicalCrownWidthM||g.DepthM>s.CanonicalCrownDepthM||g.HeightM>s.CanonicalHeightM||
       s.CrownClearanceRadiusM<.5*std::hypot(g.WidthM,g.DepthM))return Reject(Rejection::Canopy);
    if(!Near(h.HeightM,a.RootZ,.01))return Reject(Rejection::Root);
    if(!Finite(s.ColliderRadiusM)||s.ColliderRadiusM<=0.||!Finite(s.ColliderHalfHeightM)||s.ColliderHalfHeightM<s.ColliderRadiusM)return Reject(Rejection::Trunk);
    // Keep existing capsule exactly. Check at five independently measured
    // native sections along its cylindrical portion. Collider must not stick
    // materially outside wood; wood must not be >25% wider than collider.
    const double lower=s.ColliderRadiusM,upper=2.*s.ColliderHalfHeightM-s.ColliderRadiusM;
    for(std::size_t i=0;i<TrunkSections;++i)
    {
        const auto& b=g.Wood[i];const double target=lower+(upper-lower)*double(i)/double(TrunkSections-1);
        if(!b.ActualWoodReadback||!Near(b.HeightM,target,.01)||!Finite(b.MinBarkRadiusM)||!Finite(b.MaxBarkRadiusM)||!Finite(b.AxisErrorM)||!Finite(b.UncertaintyM)||
           b.AxisErrorM<0.||b.AxisErrorM>.02||b.UncertaintyM<0.||b.UncertaintyM>.01||
           b.MinBarkRadiusM-b.AxisErrorM-b.UncertaintyM<s.ColliderRadiusM||
           b.MaxBarkRadiusM+b.AxisErrorM+b.UncertaintyM>s.ColliderRadiusM*1.25||b.MaxBarkRadiusM<b.MinBarkRadiusM)return Reject(Rejection::Trunk);
    }
    if(cost.Sources!=8||!cost.Add(RawBones,CardinalPoses))return Reject(Rejection::Budget);
    // Render source native 1x and seat its measured minimum at the existing
    // physical ground. Caller must retain original collider/placement owner.
    return {Rejection::None,p.Id,p.X,p.Y,a.RootZ,p.Yaw,1.};
}
}
