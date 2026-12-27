#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBankAssemblyPlan.h"
#include <cassert>
using namespace WildwoodStudio::BankAssembly;
int main()
{
    Reach R;R.Id=127;R.Anchor={0,0,0};R.DryX=1;R.DryY=0;R.TerrainDigest[0]=1;R.WetEdge=true;R.DryShoulder=true;
    Seat A;A.Id=1;A.Role=Form::Shoulder007;A.Pose={5,0,0};A.Footprint={3,-2,7,2};A.Support.Valid=true;A.Support.Crest=1.;A.Support.VisibleSurfaceM2=4.;A.Support.MinRimBurial=.02;
    Seat B;B.Id=2;B.Role=Form::Return008;B.Pose={6,5,0};B.Footprint={4,4,8,6};B.Support.Valid=true;B.Support.Crest=.25;B.Support.VisibleSurfaceM2=1.;B.Support.MinRimBurial=.02;
    const auto Allow=[](auto){return true;};
    const auto P=Choose(R,A,{B},Allow);
    assert(P.Valid&&P.Count==2&&P.ScouredGapM>=MinimumGapM&&P.Parent.Id==1&&P.Follower.Id==2);
    auto Overlap=B;Overlap.Footprint={3,1,6,5};assert(!Choose(R,A,{Overlap},Allow).Valid);
    auto Wrong=B;Wrong.Support.Crest=.9;assert(!Choose(R,A,{Wrong},Allow).Valid);
    auto Protected=R;Protected.Outlet=true;assert(!Choose(Protected,A,{B},Allow).Valid);
    auto Empty=R;Empty.WetEdge=false;assert(!Choose(Empty,A,{B},Allow).Valid);
    const auto RejectGap=[](auto){return false;};assert(!Choose(R,A,{B},RejectGap).Valid);
    NativeProof Hold;assert(!CanActivate(P,Hold));
}
