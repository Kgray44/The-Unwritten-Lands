// Analytic fixtures, metre-space. No live ocean, sun or light parameters.
#include "../../../Source/UnwrittenLands/Performance/Perception/IndirectReach.h"
#include <cstdio>
#include <cstdlib>

using namespace Unwritten::Perception;
static void Check(bool OK, int Line)
{
    if (!OK) { std::fprintf(stderr,"failed line %d\n",Line); std::abort(); }
}
#define CHECK(X) Check(bool(X),__LINE__)

// Horizontal +Y view, z vertical, 90 degree horizontal FoV, infinite reverse Z.
static FView Facing(double Sign)
{
    FProjection::FMatrix M{};
    M[0][0]=1.;
    M[2][1]=2.;
    M[1][3]=Sign;
    M[3][2]=.1;
    return {FProjection::From(M),{}, {},1,false};
}

int main()
{
    const auto Shadow=Bit(EChannel::Shadow), Mirror=Bit(EChannel::Reflection), Light=Bit(EChannel::Light);
    const auto Checked=Shadow|Mirror|Light;
    std::array<FView,2> Cameras{Facing(1.),Facing(-1.)};
    FInputs In{};
    In.Views=std::span(Cameras).first(1);
    In.IndirectKnown=true;
    In.IndirectMask=Lighting & ~Checked;
    const FBounds Caster{{-16.,10.,4.},{.25,.25,.25},.2};
    const FIndirectReach Cross{{{32.,0.,-6.},0.,true},{0.,0.,true},.1};
    auto D=Cross.Include(Caster,In);
    CHECK(!(D.Required&Bit(EChannel::Visual)) && (D.Required&Checked)==Shadow);
    CHECK((D.Required&In.IndirectMask)==In.IndirectMask && (D.Required&Bit(EChannel::Gpu)));
    const FBounds Hill{{0.,10.,12.},{1.,1.,1.}};
    auto Sea=Cross;
    Sea.Mirror.Elevation=5.;
    D=Sea.Include(Hill,In);
    CHECK(!D.DirectViews && (D.Required&Mirror));
    // A source at -16 misses the direct edge at -10. Light reaches across it.
    auto Lamp=Cross;
    Lamp.LightRadius=6.;
    CHECK(Lamp.Include(Caster,In).Required&Light);
    const FBounds South{{-16.,-10.,4.},{.25,.25,.25},.2};
    CHECK(!(Cross.Include(South,In).Required&Checked));
    In.Views=Cameras;
    CHECK(Cross.Include(South,In).Required&Shadow);
    Cameras[1].Cut=true;
    CHECK((Cross.Include(South,In).Required&Checked)==Checked);
    Cameras[1].Cut=false;
    In.Views=In.Views.first(1);
    auto Missing=Cross;
    Missing.Mirror.Certified=false;
    Missing.Shadow.Envelope=-1.;
    Missing.LightRadius=std::numeric_limits<double>::quiet_NaN();
    CHECK((Missing.Include(South,In).Required&Checked)==Checked);
    In.IndirectKnown=false;
    CHECK((Cross.Include(South,In).Required&Lighting)==Lighting);
    In.IndirectKnown=true;
    In.CausalEntity=In.AudibleSource=true;
    In.InterestedConnections=3;
    const FMask Known=Bit(EChannel::Audio)|Bit(EChannel::Replication)|PhysicalChannels;
    CHECK((Cross.Include(South,In).Required&Known)==Known);
    In.Views={};
    D=Cross.Include(South,In);
    CHECK(!(D.Required&Lighting) && (D.Required&Known)==Known);

    // An independent analytic clip oracle. Sample moving points and their
    // images, retaining the exact tangency case. The conservative envelope
    // can overestimate contribution but cannot reject an observed witness.
    const auto Seen=[](FPoint A) {
        return A.Y>=.1 && std::abs(A.X)<=A.Y && 2.*std::abs(A.Z)<=A.Y;
    };
    const auto& P=Cameras[0].Projection;
    int ShadowHits=0, MirrorHits=0, Excluded=0;
    for (int X=-32;X<=32;X+=2)
    for (int Y=-4;Y<=24;Y+=2)
    for (int Z=-2;Z<=18;Z+=2)
    {
        const FBounds Box{{double(X),double(Y),double(Z)},{.5,.5,.5},.25};
        if (P.Potential(Box)) continue;
        ++Excluded;
        const FShadowSweep S{{24.,5.,-9.},.5,true};
        const FMirrorReach M{3.,.5,true};
        const bool Cast=S.Potential(P,Box),Reflect=M.Potential(P,Box);
        for (int K=0;K<8;++K)
        {
            const FPoint A{X+((K&1)?.5:-.5),Y+((K&2)?.5:-.5),Z+((K&4)?.5:-.5)+.25};
            if (Seen({A.X+.5,A.Y,6.-A.Z})) { ++MirrorHits; CHECK(Reflect); }
            for (int J=0;J<=8;++J)
            {
                const double T=J/8.;
                if (Seen({A.X+24.*T,A.Y+5.*T+.5,A.Z-9.*T})) { ++ShadowHits; CHECK(Cast); }
            }
        }
    }
    CHECK(ShadowHits>0 && MirrorHits>0);
    std::printf("PASS outside %d shadow witnesses %d mirror witnesses %d\n",Excluded,ShadowHits,MirrorHits);
}
