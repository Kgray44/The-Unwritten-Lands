#include "../../Source/UnwrittenLands/WildwoodStudio/PveMidstoryPilot.h"
#include <cassert>
int main()
{
    using namespace WildwoodStudio;
    using namespace PveMidstoryPilot;
    PrivateApproval a{true,true,true,true,true,71,5,-7,88.,-100.,20.};
    NativeGeometry g{NativeWidthM,NativeDepthM,NativeHeightM,NativeRootOffsetM,{},true,true,true};
    PhysicalSlot s{};
    s.Canonical.Id=71;s.Canonical.Kind=ForestArt::Role::Aspen;s.Canonical.Interaction=ForestArt::Contact::Trunk;
    s.Canonical.X=88.;s.Canonical.Y=-100.;s.Canonical.Z=19.99;s.Canonical.EmbedM=.01;s.Canonical.Yaw=.7;s.Canonical.Scale=1.08;
    s.Site.Valid=true;s.Site.HeightM=20.;s.Site.Slope=.08;s.Site.Moisture=.58;s.Site.Exposure=.45;s.Site.DrainageDistanceM=40.;
    s.CanonicalCrownWidthM=10.;s.CanonicalCrownDepthM=10.;s.CanonicalHeightM=13.;s.ColliderRadiusM=.17;s.ColliderHalfHeightM=1.8;
    s.CrownClearanceRadiusM=7.;s.ArrivalDistanceM=100.;s.CanonicalSeatActual=s.CanonicalColliderActual=s.EntireHaloActual=true;s.SeatErrorM=.001;
    for(unsigned i=0;i<TrunkSections;++i){g.Wood[i]={.17+(3.6-.34)*double(i)/double(TrunkSections-1),.181,.198,.003,.003,true};}
    WindBudget::Cost c;for(unsigned i=0;i<8;++i)assert(c.Add(800,8));
    const auto original=s.Canonical;auto f=ReviewOne(a,g,s,c);
    assert(f.Accepted()&&f.StableId==71&&f.RootX==88.&&f.RootY==-100.&&f.RootZ==20.&&f.Yaw==.7&&f.RenderScale==1.&&s.Canonical==original&&c.Sources==8);
    auto rejected=a;rejected.PhysicalProfileReviewed=false;assert(ReviewOne(rejected,g,s,c).Why==Rejection::Approval);
    auto changed=s;changed.Canonical.Id=72;assert(ReviewOne(a,g,changed,c).Why==Rejection::Identity);
    changed=s;changed.EntireHaloActual=false;assert(ReviewOne(a,g,changed,c).Why==Rejection::Pose);
    changed=s;changed.Site.Wet=true;assert(ReviewOne(a,g,changed,c).Why==Rejection::Habitat);
    auto wrong=g;wrong.HeightM=11.39044506;assert(ReviewOne(a,wrong,s,c).Why==Rejection::MeasuredGeometry);
    changed=s;changed.CanonicalCrownWidthM=5.;assert(ReviewOne(a,g,changed,c).Why==Rejection::Canopy);
    changed=s;changed.Site.HeightM=20.2;assert(ReviewOne(a,g,changed,c).Why==Rejection::Root);
    wrong=g;wrong.Wood[2].ActualWoodReadback=false;assert(ReviewOne(a,wrong,s,c).Why==Rejection::Trunk);
    wrong=g;wrong.Wood[2].MinBarkRadiusM=.12;assert(ReviewOne(a,wrong,s,c).Why==Rejection::Trunk);
    wrong=g;wrong.Wood[2].MaxBarkRadiusM=.30;assert(ReviewOne(a,wrong,s,c).Why==Rejection::Trunk);
    auto full=c;assert(full.Add(1564,8));assert(ReviewOne(a,g,s,full).Why==Rejection::Budget);
}
