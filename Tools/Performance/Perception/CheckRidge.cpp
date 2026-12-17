// C++20, synthetic geometry only. No Unreal, capture or file access.
#include "../../../Source/UnwrittenLands/Performance/Perception/RidgeHint.h"
#include <cstdio>
#include <cstdlib>

using namespace Unwritten::Perception;

static void Check(bool Ok,int Line)
{
    if (!Ok) { std::fprintf(stderr,"FAIL line %d\n",Line); std::exit(1); }
}
#define EXPECT(X) Check(bool(X),__LINE__)

static FRidgeStamp Stamp()
{
    return {11,42,1000,3,8,ERidgeCamera::ThirdPerson};
}

static FView Camera(FPoint Eye={},unsigned Axis=2,double Forward=1.,double Near=.1)
{
    FProjection::FMatrix M{};
    const std::array O{Eye.X,Eye.Y,Eye.Z};
    const auto U=(Axis+1)%3, V=(Axis+2)%3;
    M[U][0]=1.;
    M[V][1]=1.;
    M[Axis][3]=Forward;
    M[3]={-O[U],-O[V],Near,-Forward*O[Axis]};
    return {FProjection::From(M),Eye,{},Stamp().CutEpoch,false};
}

static FRidgeFace Wall()
{
    return {Stamp(),{{0,0,10},{2,2,1},0.},2,true,true};
}

static FBounds Target()
{
    return {{0,0,20},{1,1,1},0.};
}

static bool Hint(const FView& View,const FBounds& Box,const FRidgeFace& Face,FRidgeStamp At=Stamp())
{
    FRidgeHints H;
    const auto Reason=H.Reason(At,View,Box,Face);
    EXPECT(Reason==0 || Reason==EReason::OcclusionHint);
    EXPECT(H.Tests()==1 && H.Rays()<=8);
    return Reason!=0;
}

// Independent segment/open-solid slab clipping. No face selection, clip
// planes or corner projection. Reject tangencies and points beyond the ray.
static bool Intercepts(FPoint Eye,FPoint P,const FBounds& Solid)
{
    double Enter=0., Exit=1.;
    const auto Slab=[&](double A,double B,double Center,double Extent)
    {
        if (A==B) return std::abs(A-Center)<Extent;
        const double L=(Center-Extent-A)/(B-A), R=(Center+Extent-A)/(B-A);
        Enter=(std::max)(Enter,(std::min)(L,R));
        Exit=(std::min)(Exit,(std::max)(L,R));
        return Enter<Exit;
    };
    const auto C=Solid.Center, H=Solid.Half;
    return Slab(Eye.X,P.X,C.X,H.X) && Slab(Eye.Y,P.Y,C.Y,H.Y) && Slab(Eye.Z,P.Z,C.Z,H.Z);
}

static void Brute()
{
    unsigned Cases=0, Hints=0, Rays=0, Clear=0;
    for (unsigned A=0;A<3;++A) for (double S:{-1.,1.})
    {
        const auto Point=[&](double Horizontal,double Vertical,double Depth)
        {
            std::array<double,3> P{};
            P[A]=Depth;
            P[(A+1)%3]=Horizontal;
            P[(A+2)%3]=Vertical;
            return FPoint{P[0],P[1],P[2]};
        };
        const FRidgeFace Face{Stamp(),{Point(-2.,1.,S*10.),{2.,2.,2.},0.},A,true,true};
        for (double Pan:{-3.,0.,3.}) for (double Motion:{0.,.75})
        {
            const FPoint Eye=Point(Pan,1.,0.);
            const auto V=Camera(Eye,A,S);
            for (int I=-14;I<=6;++I) for (int J=-5;J<=7;++J)
            {
                const FBounds Box{Point(double(I),double(J),S*20.),{.5,1.,.75},Motion};
                ++Cases;
                const bool Hidden=Hint(V,Box,Face);
                Hints+=Hidden ? 1u : 0u;
                bool VisibleRay=false;
                // Sample the entire expanded volume, including all corners,
                // faces, edges and interior sections. Check both outcomes.
                for (int X=-2;X<=2;++X) for (int Y=-2;Y<=2;++Y) for (int Z=-2;Z<=2;++Z)
                {
                    const FPoint P{Box.Center.X+X*(Box.Half.X+Motion)*.5,
                                   Box.Center.Y+Y*(Box.Half.Y+Motion)*.5,
                                   Box.Center.Z+Z*(Box.Half.Z+Motion)*.5};
                    if (!Intercepts(Eye,P,Face.Solid)) VisibleRay=true;
                    ++Rays;
                }
                EXPECT(!Hidden || !VisibleRay);
                Clear+=VisibleRay ? 1u : 0u;
            }
        }
    }
    EXPECT(Cases==9828 && Rays==Cases*125 && Hints>500 && Clear>500);
    std::printf("regions=%u hints=%u sampled_rays=%u revealed_regions=%u false_hints=0\n",
                Cases,Hints,Rays,Clear);
}

static void Fallback()
{
    const auto V=Camera();
    const auto B=Target();
    const auto F=Wall();
    EXPECT(Hint(V,B,F));
    auto Box=B;
    Box.Center.X=4.;
    EXPECT(Intercepts(V.Eye,Box.Center,F.Solid)); // centre-only test would fail
    EXPECT(!Hint(V,Box,F));
    Box.Center.X=3.;
    EXPECT(Hint(V,Box,F));
    Box.Motion=.5;
    EXPECT(!Hint(V,Box,F));
    Box=B;
    Box.Center.Z=11.;
    EXPECT(!Hint(V,Box,F));
    Box.Center.Z=5.;
    EXPECT(!Hint(V,Box,F));
    Box=B;
    Box.Half.X=-1.;
    EXPECT(!Hint(V,Box,F));
    Box=B;
    Box.Motion=std::numeric_limits<double>::infinity();
    EXPECT(!Hint(V,Box,F));
    Box=B;
    Box.Center.X=std::numeric_limits<double>::quiet_NaN();
    EXPECT(!Hint(V,Box,F));
    Box={{4.,0.,18.},{0.,0.,0.},0.};
    EXPECT(!Hint(V,Box,F)); // exactly on the right edge
    Box.Center.X=std::nextafter(4.,0.);
    EXPECT(!Hint(V,Box,F));
    auto Face=F;
    Face.Complete=false;
    EXPECT(!Hint(V,B,Face)); // interior hole
    Face=F;
    Face.Opaque=false;
    EXPECT(!Hint(V,B,Face));
    Face=F;
    Face.Solid.Motion=.01;
    EXPECT(!Hint(V,B,Face));
    Face=F;
    Face.Axis=3;
    EXPECT(!Hint(V,B,Face));
    Face=F;
    Face.Solid.Half.Y=0.;
    EXPECT(!Hint(V,B,Face));
    EXPECT(!Hint(Camera({},2,1.,9.1),B,F)); // blocker clipped at near
    EXPECT(!Hint(Camera({0.,0.,10.}),B,F)); // inside solid
    auto Bad=V;
    Bad.Cut=true;
    EXPECT(!Hint(Bad,B,F));
    Bad=V;
    Bad.Eye.X=.01; // inconsistent origin
    EXPECT(!Hint(Bad,B,F));
    Bad=V;
    Bad.Projection={};
    EXPECT(!Hint(Bad,B,F));
    Bad=V;
    Bad.Projection.Planes[5].Offset=std::numeric_limits<double>::quiet_NaN();
    EXPECT(!Hint(Bad,B,F));
}

static void Disocclusion()
{
    const auto B=Target();
    auto F=Wall();
    auto Now=Stamp();
    const auto V=Camera();
    for (int I=0; I<6; ++I)
    {
        auto Changed=Now;
        switch (I)
        {
        case 0: ++Changed.Epoch; break;
        case 1: ++Changed.Geometry; break;
        case 2: ++Changed.ViewKey; break;
        case 3: ++Changed.CutEpoch; break;
        case 4: ++Changed.Frame; break;
        default: Changed.Camera=ERidgeCamera::FirstPerson; break;
        }
        EXPECT(!Hint(V,B,F,Changed));
    }
    F.Stamp.Camera=ERidgeCamera::Unknown;
    EXPECT(!Hint(V,B,F,F.Stamp));
    F=Wall();
    F.Stamp.ViewKey=0;
    EXPECT(!Hint(V,B,F,F.Stamp));
    F=Wall();
    unsigned Reveals=0;
    for (unsigned I=0;I<120;++I)
    {
        const bool Reveal=(I%2)!=0;
        const auto View=Camera({Reveal ? 6. : 0.,0.,0.});
        ++Now.Frame;
        EXPECT(!Hint(View,B,F,Now)); // even one tick stale
        F.Stamp=Now;
        EXPECT(Hint(View,B,F,Now)==!Reveal);
        if (Reveal)
        {
            EXPECT(!Intercepts(View.Eye,B.Center,F.Solid));
            ++Reveals;
        }
    }
    EXPECT(Reveals==60);
    std::printf("rapid_reveals=%u stale_replays_refused=120\n",Reveals);
}

static void BudgetAndDemand()
{
    const auto B=Target();
    const auto F=Wall();
    std::array Views{Camera(),Camera({6.,0.,0.})};
    std::array Players{FPlayer{B.Center,1.}};
    FInputs In{};
    In.Views=Views;
    In.AuthorityPlayers=Players;
    In.InterestedConnections=2;
    In.AudibleSource=true;
    In.CoarseHorizon=true;
    const auto Before=Evaluate(B,In);
    FRidgeHints None(0), Work(1000);
    EXPECT(!None.Reason(Stamp(),Views[0],B,F) && !None.Tests());
    for (unsigned I=0;I<FRidgeHints::LimitPerView;++I)
        EXPECT(Work.Reason(Stamp(),Views[0],B,F)==EReason::OcclusionHint);
    EXPECT(!Work.Reason(Stamp(),Views[0],B,F));
    EXPECT(Work.Tests()==64 && Work.Rays()==512);
    auto Other=F;
    ++Other.Stamp.ViewKey;
    EXPECT(!Hint(Views[1],B,Other,Other.Stamp));
    const auto After=Evaluate(B,In);
    const FMask Hard=Lighting|PhysicalChannels|Bit(EChannel::Replication)|Bit(EChannel::Audio)|
                     Bit(EChannel::Visual)|Bit(EChannel::Prepared);
    EXPECT((After.Required&Hard)==Hard && After.DirectViews==3 && After.PlayerUnion==1);
    EXPECT(Before.Required==After.Required && Before.Optional==After.Optional && Before.Reasons==After.Reasons);
    std::printf("max_tests=%u max_corner_rays=%u advisory_only=1\n",Work.Tests(),Work.Rays());
}

int main()
{
    Fallback();
    Disocclusion();
    BudgetAndDemand();
    Brute();
    return 0;
}
