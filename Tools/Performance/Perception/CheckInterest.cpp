// Synthetic O11.8 regression, C++20. No network, renderer or world mutation.
// Inputs are already trusted authority samples. No client position inference.
#include "../../../Source/UnwrittenLands/Performance/Perception/Channels.h"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <span>

using namespace Unwritten::Perception;

namespace
{
void Check(bool ok, int line)
{
    if (!ok) { std::fprintf(stderr,"FAIL synthetic interest at line %d\n",line); std::exit(1); }
}
#define EXPECT(expr) Check(bool(expr),__LINE__)

// Independent closest-point test against a closed box. Include exact tangency.
bool Touch(const FPlayer& player,const FBounds& box)
{
    const auto square=[](double v,double c,double h) {
        const double d=v-std::clamp(v,c-h,c+h);
        return d*d;
    };
    const FPoint p=player.Position, c=box.Center, h=box.Half;
    const double r=player.Radius+box.Motion;
    return square(p.X,c.X,h.X)+square(p.Y,c.Y,h.Y)+square(p.Z,c.Z,h.Z)<=r*r;
}

FView Camera(FPoint eye,double sign,bool cut)
{
    FProjection::FMatrix m{};
    m[0][0]=sign;
    m[1][1]=1.;
    m[2][3]=sign;
    m[3]={-sign*eye.X,-eye.Y,.1,-sign*eye.Z};
    FView view{FProjection::From(m),eye,{true,.2,3.,.5},cut ? 2u : 1u,cut};
    EXPECT(view.Projection.Valid);
    return view;
}

struct Counts
{
    unsigned checks{},remoteHidden{},interestOnly{},safetyOnly{},predicted{};
};

void Verify(const FBounds& box,FInputs in,Counts& totals)
{
    FMask players=0;
    for (std::size_t i=0;i<in.AuthorityPlayers.size();++i)
        if (Touch(in.AuthorityPlayers[i],box)) players|=FMask{1}<<i;
    const bool physical=players!=0 || in.CausalEntity;
    const FMask mandatory=Bit(EChannel::Canonical)|Bit(EChannel::Abstract);
    const FMask network=Bit(EChannel::Replication);
    const FMask scope=mandatory|PhysicalChannels|network;
    FMask expected=mandatory;
    if (physical) expected|=PhysicalChannels;
    if (in.InterestedConnections) expected|=network|Bit(EChannel::Authority);
    const auto d=Evaluate(box,in);
    EXPECT(!d.Overflow && d.PlayerUnion==players && d.Connections==in.InterestedConnections);
    EXPECT((d.Required&scope)==expected && !(d.Optional&scope) && !(d.Optional&d.Required));
    EXPECT(bool(d.Reasons[static_cast<unsigned>(EChannel::Collision)]&Safety)==bool(players));
    EXPECT(bool(d.Reasons[static_cast<unsigned>(EChannel::Interaction)]&Causal)==in.CausalEntity);
    EXPECT(bool(d.Reasons[static_cast<unsigned>(EChannel::Replication)]&Connection)==bool(in.InterestedConnections));
    if (physical)
    {
        constexpr auto deps=Bit(EChannel::Component)|Bit(EChannel::Cpu)|Bit(EChannel::Asset)|Bit(EChannel::Prepared);
        EXPECT((d.Required&deps)==deps);
    }
    if (in.Views.empty())
    {
        EXPECT(!(d.Required&(Lighting|Bit(EChannel::Visual)|Bit(EChannel::Gpu))));
        EXPECT(!d.DirectViews && !d.PredictedViews);
    }
    else
    {
        if (in.Views.front().Cut) EXPECT(!d.PredictedViews);
        if (players && !(players&1u) && !d.DirectViews) ++totals.remoteHidden;
        if (d.PredictedViews) ++totals.predicted;
    }
    if (!physical && d.Connections) ++totals.interestOnly;
    if (players && !d.Connections) ++totals.safetyOnly;
    ++totals.checks;
}

void Travel()
{
    // Two out-and-back cycles. One local host camera, up to three remote
    // players. Connection bit positions intentionally differ from pawn order.
    for (unsigned n=1;n<=4;++n)
    {
        Counts totals;
        for (int step=0;step<=48;++step)
        {
            const int phase=step%24;
            const double distance=phase<=12 ? phase : 24-phase;
            const std::array<FPlayer,4> players{{
                {{0.,0.,distance},1.},{{0.,0.,-distance},1.},
                {{distance,0.,0.},2.},{{-distance,0.,0.},2.}
            }};
            const double sign=phase<12 ? 1. : -1.;
            const FPoint eye=players.front().Position;
            const std::array<FView,3> views{Camera(eye,sign,false),Camera(eye,-sign,true),Camera(eye,-sign,false)};
            for (int x=-12;x<=12;x+=3)
            for (int z=-12;z<=12;z+=3)
            {
                const FBounds box{{double(x),0.,double(z)},{.5,.5,.5},.5};
                FInputs in{};
                in.AuthorityPlayers=std::span<const FPlayer>(players).first(n);
                in.IndirectKnown=true;
                in.CausalEntity=x==12 && z==-12 && phase<12;
                // Alternate explicit interest independently of local visibility.
                if (step%3 && x>=0) in.InterestedConnections=FMask{1}<<(n+1);
                if (step%5==0 && z<0) in.InterestedConnections|=1u;
                Verify(box,in,totals);
                for (const auto& v:views)
                {
                    in.Views=std::span<const FView>(&v,1);
                    Verify(box,in,totals);
                }
            }
        }
        EXPECT(totals.checks==49u*81u*4u && totals.interestOnly && totals.safetyOnly && totals.predicted);
        EXPECT((n>1)==(totals.remoteHidden>0));
        std::printf("synthetic players=%u checks=%u hidden_remote_only=%u interest_only=%u safety_only=%u\n",
                    n,totals.checks,totals.remoteHidden,totals.interestOnly,totals.safetyOnly);
    }
}

void Rejoin()
{
    // Same region and connection bit. The authority advances the request
    // serial on slot reuse. A distinct world epoch may restart serials.
    const FRegion region{{1166,5,512.,84.,17,3,true},-1,1,0};
    const FToken old{region,4,7,EChannel::Replication};
    const FToken fresh{region,4,8,EChannel::Replication};
    const FToken travel{region,5,1,EChannel::Replication};
    const FBounds box{{0.,0.,0.},{.5,.5,.5},.5};
    const std::array<FPlayer,2> players{{{{9.,0.,0.},1.},{{2.,0.,0.},1.}}};
    FInputs in{};
    in.AuthorityPlayers=players;
    in.InterestedConnections=2;
    const auto joined=Evaluate(box,in);
    EXPECT(joined.PlayerUnion==2 && joined.Connections==2);
    FChannelState channel;
    EXPECT(channel.Begin(old,1,Connection));
    in.InterestedConnections=0;
    EXPECT((Evaluate(box,in).Required&PhysicalChannels)==PhysicalChannels);
    in.AuthorityPlayers=in.AuthorityPlayers.first(1);
    EXPECT(!(Evaluate(box,in).Required&(PhysicalChannels|Bit(EChannel::Replication))));
    EXPECT(channel.Cancel(old) && !channel.Confirm(old,2,true));
    EXPECT(!channel.Release(old,false,true,0) && !channel.Begin(fresh,2,Connection));
    EXPECT(channel.Release(old,true,true,0) && !channel.Begin(old,3,Connection));
    const std::array<FPlayer,2> replacement{{players[0],{{-2.,0.,0.},1.}}};
    in.AuthorityPlayers=replacement;
    in.InterestedConnections=2;
    const auto rejoined=Evaluate(box,in);
    EXPECT(rejoined.PlayerUnion==2 && rejoined.Connections==2);
    EXPECT((rejoined.Required&PhysicalChannels)==PhysicalChannels);
    EXPECT(channel.Begin(fresh,3,Connection) && !channel.Confirm(old,4,true));
    EXPECT(channel.Confirm(fresh,4,true) && !channel.Activate(old,5,true));
    EXPECT(channel.Activate(fresh,5,true) && !channel.Retire(6,true));
    in.InterestedConnections=0;
    const auto local=Evaluate(box,in);
    EXPECT(!(local.Required&Bit(EChannel::Replication)) && (local.Required&PhysicalChannels)==PhysicalChannels);
    EXPECT(channel.Retire(6,false) && !channel.Release(old,true,true,0));
    EXPECT(channel.Release(fresh,true,true,0) && channel.Begin(travel,7,Connection));
    EXPECT(!channel.Confirm(fresh,8,true) && channel.Confirm(travel,8,true));
}
}

int main()
{
    Travel();
    Rejoin();
    std::puts("PASS synthetic camera-independent interest and stale tickets");
}
