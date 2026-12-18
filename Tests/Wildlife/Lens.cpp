// Optional detached compatibility test. Add the Expansion provider's
// Source/UnwrittenLands directory to the include path. No game launch.
#include "../../Source/UnwrittenLands/Wildlife/WildRelevance.h"
#include <cassert>
#include <cstdio>

struct Region
{
    struct Guid
    {
        unsigned A,B,C,D;
        bool IsValid() const {return A || B || C || D;}
    } Id{1,7,0,0}, World{0,0,1,0};
    unsigned Terrain=783, Serial=1;
    struct Point {double X,Y,Z;} Center{0,0,10000};
    double RadiusCm=5300., Clock=26., HearingCm=9500.;
    bool bAlarm=false, bCovered=true;
    int Members=6;
};

int main()
{
    using namespace Unwritten::Perception;
    using namespace Unwritten::Perception::Expansion;
    Region R;
    const auto S=Wilds::Subject(R,3);
    assert(S.Key.Valid() && S.Key.IdHigh && S.Key.Id==0 && S.Bounds.Half.X==53.);
    assert(S.Influence && S.Influence->Half.X==148.);
    FInputs Inputs{};
    const auto NoView=Resolve(S,Inputs);
    assert(NoView.ServerAwake && NoView.ContinuityRequired);
    FView V{};
    FProjection::FMatrix Matrix{};
    Matrix[0][0]=-1.; Matrix[1][1]=1.; Matrix[2][3]=-1.; Matrix[3][2]=.1;
    V.Projection=FProjection::From(Matrix);
    Inputs.Views={&V,1};
    Inputs.AudibleSource=true;
    Inputs.InterestedConnections=2;
    const auto Away=Resolve(S,Inputs);
    assert(!Away.Demand.DirectViews && Away.ServerAwake && Away.ContinuityRequired);
    assert(Away.Demand.Required & Bit(EChannel::Audio));
    assert(Away.Demand.Required & Bit(EChannel::Shadow));
    assert(Away.Demand.Required & Bit(EChannel::Reflection));
    assert(Away.Demand.Required & Bit(EChannel::Replication));
    Matrix[0][0]=1.; Matrix[2][3]=1.;
    V.Projection=FProjection::From(Matrix);
    assert(Resolve(S,Inputs).Demand.DirectViews);
    ++R.Serial;
    R.bAlarm=true;
    auto Alarm=Wilds::Subject(R,3);
    assert(Alarm.Key!=S.Key && Resolve(Alarm,Inputs).ServerAwake);
    assert(Alarm.Key!=Wilds::Subject(R,4).Key);
    R.World={};
    R.bCovered=false;
    auto Unknown=Wilds::Subject(R,0);
    assert(!Unknown.State.Known && !Unknown.Key.Valid());
    assert(Resolve(Unknown,Inputs).NeedsCoverage);
    std::puts("PASS detached Wildlife / Expansion authority, indirect, hearing, peer, turn, epoch, fallback");
}
