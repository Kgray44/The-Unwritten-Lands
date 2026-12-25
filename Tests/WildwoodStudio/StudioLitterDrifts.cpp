#include "../../Source/UnwrittenLands/WildwoodStudio/StudioGroundLife.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include "ScannedBounds20261224.h"
#include "CC0FreshBounds20261224.h"
#include <cassert>
#include <set>
#include <cstdio>
using namespace WildwoodStudio;
namespace A=ForestArt;
static TerrainSample DryPlane(double x,double y){
    TerrainSample s;s.Valid=true;s.HeightM=.035*x+.06*y;s.NormalX=-.035/std::sqrt(1.004825);s.NormalY=-.06/std::sqrt(1.004825);s.NormalZ=1./std::sqrt(1.004825);s.Slope=std::sqrt(.004825);s.CanopyPotential=.85;s.Moisture=.70;s.Exposure=.30;return s;
}
int main(){
    constexpr auto seed=UINT64_C(0x57494c44574f4f44);
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const auto fullClear=[](double,double,double){return true;};
    const auto clear=[](double,double y,double radius){return y-radius>6.;};
    std::vector<GroundLife::DriftShelter> shelters={{31,1,4.,4.,.4,.8,.6},{32,2,9.,9.,1.5,2.1,.5},{33,3,12.,4.,.9,.6,.4}};
    auto saturated=GroundLife::Plan(seed,0,0,DryPlane,fullClear);const auto saturatedBefore=saturated;
    assert(saturated.size()==GroundLife::TileCap&&GroundLife::AppendDrifts(seed,0,0,DryPlane,fullClear,shelters,saturated).Accepted==0&&saturated==saturatedBefore);
    auto old=GroundLife::Plan(seed,0,0,DryPlane,clear),next=old;
    auto proof=GroundLife::AppendDrifts(seed,0,0,DryPlane,clear,shelters,next);
    std::printf("Initial fixture baseline=%zu accepted=%u requested=%u rejected=%u\n",old.size(),proof.Accepted,proof.Requested,proof.Rejected);
    assert(proof.Accepted>0&&proof.Accepted+proof.Rejected==proof.Requested&&proof.Accepted<=GroundLife::DriftTileCap&&next.size()<=GroundLife::TileCap);
    assert(std::equal(old.begin(),old.end(),next.begin())&&next.size()==old.size()+proof.Accepted);
    auto repeat=old;const auto proof2=GroundLife::AppendDrifts(seed,0,0,DryPlane,clear,shelters,repeat);assert(repeat==next&&proof2.Accepted==proof.Accepted);
    std::reverse(shelters.begin(),shelters.end());repeat=old;GroundLife::AppendDrifts(seed,0,0,DryPlane,clear,shelters,repeat);assert(repeat==next);
    std::set<std::uint64_t> ids,clusters;
    for(const auto& p:next){
        assert(ids.insert(p.Id).second);
        if(!p.DriftParent)continue;
        assert(p.DriftCluster&&p.X>.4&&p.X<15.6&&p.Y>.4&&p.Y<15.6&&p.DriftKind>=1&&p.DriftKind<=3);
        clusters.insert(p.DriftCluster);const auto* form=Verdant::Arbor::Litter::Find(p.Code);
        assert(form&&p.Scale>=form->MinScale&&p.Scale<=form->MaxScale&&std::abs(p.Z-DryPlane(p.X,p.Y).HeightM)<1.e-9);
    }
    assert(clusters.size()<=GroundLife::DriftClusterCap);
    auto empty=old;assert(GroundLife::AppendDrifts(seed,0,0,DryPlane,clear,{},empty).Accepted==0&&empty==old);
    const auto wet=[](double x,double y){auto s=DryPlane(x,y);s.Wet=true;s.WaterDepthM=.02;return s;};
    const auto steep=[](double x,double y){auto s=DryPlane(x,y);s.Slope=.7;s.NormalZ=.81;return s;};
    const auto blocked=[](double,double,double){return false;};
    assert(GroundLife::AppendDrifts(seed,0,0,wet,clear,shelters,empty).Accepted==0&&empty==old);
    assert(GroundLife::AppendDrifts(seed,0,0,steep,clear,shelters,empty).Accepted==0&&empty==old);
    assert(GroundLife::AppendDrifts(seed,0,0,DryPlane,blocked,shelters,empty).Accepted==0&&empty==old);
    std::printf("Synthetic original=%zu actual-plane candidate drifts=%u clusters=%zu\n",old.size(),proof.Accepted,clusters.size());
    // Exact physical Studio terrain and actual source scan bounds used by
    // the existing art planner, not a noise-only synthetic world.
    TerrainRecipe recipe;recipe.HalfExtentM=256.;recipe.CellM=4.;recipe.ReliefM=84.;recipe.FineReliefM=.055;
    TerrainField field;assert(field.Build(recipe,true,true));AdaptiveMesh mesh;AdaptivePlan adaptive;assert(BuildStudioAdaptive(field,mesh,adaptive));
    auto metrics=NativeGroundReadbackFixture();PopulateCC0ActualBounds(metrics);metrics.SpatialLayers=true;metrics.GeologicalLayers=true;
    metrics.Scans[unsigned(A::Role::AspenYoung)][0]={1.78753,1.78271,4.99879};metrics.Scans[unsigned(A::Role::SpruceYoung)][0]={3.21357,3.74560,7.70675};
    metrics.Scans[unsigned(A::Role::AlderYoung)][0]={.89097,.77872,.97941};metrics.Scans[unsigned(A::Role::AlderYoung)][1]={1.35825,1.59319,1.02252};metrics.Scans[unsigned(A::Role::AlderYoung)][2]={.37996,.38006,.41616};
    const auto sample=[&](double a,double b){
        const auto q=mesh.Query(a,b);A::Site h{};
        if(q.Valid&&std::abs(a)<256.&&std::abs(b)<256.)h={true,q.HeightM,q.DepthM,q.NX,q.NY,q.NZ,std::hypot(q.NX,q.NY)/q.NZ,q.Moisture,q.Exposure,q.Canopy,q.Fern,q.Rock,q.DrainageM,q.Channel,q.Wet};
        return h;
    };
    unsigned total=0;ids.clear();
    for(const auto& tile:{std::pair{0,11},std::pair{-1,11},std::pair{1,11},std::pair{0,10},std::pair{0,12},std::pair{-4,-7},std::pair{-3,-7},std::pair{-4,-6},std::pair{-5,-7},std::pair{-4,-8}}){
        const auto art=A::PlanTile(seed,tile.first,tile.second,sample,A::NoExtraClearance{},&metrics);
        std::vector<GroundLife::DriftShelter> parents;
        for(const auto& p:art.Items){
            const unsigned kind=A::Mature(p.Kind)||A::Young(p.Kind)||p.Kind==A::Role::Root||p.Kind==A::Role::ScanRoot||p.Kind==A::Role::Stump?1u:
              p.Kind==A::Role::Deadwood||p.Kind==A::Role::ScanDeadfall?2u:p.Kind==A::Role::Moss||p.Kind==A::Role::Stone||p.Kind==A::Role::Cliff?3u:0u;
            if(!kind)continue;
            const double radius=std::clamp(p.HeelRadiusM,.1,2.);
            parents.push_back({p.Id,kind,p.X,p.Y,A::FittedLong(p)?p.FootprintYaw:p.Yaw,A::FittedLong(p)?p.HalfLengthM:radius,A::FittedLong(p)?p.HalfWidthM:radius});
        }
        const auto clearArt=[&](double x,double y,double radius){
            A::Placement p;p.X=x;p.Y=y;p.HeelRadiusM=radius;
            for(const auto& q:art.Items)if(q.Interaction==A::Contact::Obstacle&&A::PhysicalConflict(p,q))return false;return true;
        };
        auto base=GroundLife::Plan(seed,tile.first,tile.second,sample,clearArt),trial=base;
        const auto checked=GroundLife::AppendDrifts(seed,tile.first,tile.second,sample,clearArt,parents,trial);
        assert(std::equal(base.begin(),base.end(),trial.begin())&&trial.size()<=GroundLife::TileCap&&checked.Accepted<=GroundLife::DriftTileCap);
        for(const auto& p:trial)assert(ids.insert(p.Id).second);
        total+=checked.Accepted;
        std::printf("physical tile=%d,%d parents=%zu baseline=%zu added=%u requested=%u\n",tile.first,tile.second,parents.size(),base.size(),checked.Accepted,checked.Requested);
    }
    assert(total>0);
    std::printf("Actual physical field drift candidate count=%u, native render/contact NOT RUN\n",total);
}
