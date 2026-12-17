// C++20. Synthetic cameras and layouts only. No raster or timing claims.
#include "../../../Source/UnwrittenLands/Performance/Perception/ScreenBounds.h"
#include <cstdio>
#include <cstdlib>
#include <memory>

using namespace Unwritten::Perception;
namespace O=Unwritten::Observatory;
using Role=O::EViewRole;
using Matrix=FProjection::FMatrix;

static void Check(bool ok,int line)
{
    if (!ok) { std::fprintf(stderr,"FAIL at line %d\n",line); std::exit(1); }
}
#define EXPECT(expr) Check(bool(expr),__LINE__)

static constexpr std::uint64_t Tick=(1ull<<32)+42;
static constexpr O::FViewSample Ref{Tick,
    {640,360,1000,700,.8f,1,4,1040,810,13,17,20,55,1,true},7,90.f,false};

static Matrix Perspective()
{
    Matrix m{};
    m[0][0]=m[1][1]=m[2][3]=1.;
    m[3][2]=.1;
    return m;
}

static void Layout()
{
    const FScreenCamera cam(Perspective(),Tick,7,Role::Host);
    const auto bound=cam.Project({{0,0,10},{1,1,0}});
    EXPECT(bound);
    auto journal=std::make_unique<O::FViewJournal>(Role::Host);
    journal->Append(Ref);
    EXPECT(journal->Read(Tick,Tick+1).Status==O::EViewStatus::Pending);
    auto end=Ref;
    ++end.Frame;
    journal->Append(end);
    EXPECT(journal->Read(Tick,Tick+1).Status==O::EViewStatus::Complete);
    O::FViewSample sample;
    EXPECT(journal->Copy(0,sample));
    // Full precision boundaries intentionally round outward, even at integers.
    const auto e=bound->Resolve(sample,journal->Role,.25,2.5);
    EXPECT(e);
    const auto r=e->Raster, o=e->Output;
    EXPECT(r.Left==300 && r.Right==366 && r.Top==178 && r.Bottom==216 && r.Area()==66*38);
    EXPECT(o.Left==467 && o.Right==573 && o.Top==367 && o.Bottom==443 && o.Area()==106*76);
    // All eight corners outside. The viewport is still covered.
    const auto full=cam.Project({{0,0,10},{20,20,1}});
    EXPECT(full);
    const auto all=full->Resolve(Ref,Role::Host,3.,1.);
    EXPECT(all && all->Output.Area()==700000 && all->Raster.Area()==230400);
    EXPECT(all->Output.Top==55 && all->Raster.Left==13);
    const auto point=cam.Project({{0,0,10},{0,0,0}});
    EXPECT(point);
    const auto thin=point->Resolve(Ref,Role::Host,0.,0.);
    EXPECT(thin && thin->Raster.Area() && thin->Output.Area());
    // Offscreen before motion inflation. The visible strip must be retained.
    EXPECT(!cam.Project({{11,0,10},{.5,.5,.1}}));
    EXPECT(cam.Project({{11,0,10},{.5,.5,.1},1.}));
    EXPECT(!bound->Resolve(Ref,Role::Peer,1.,1.));
    for (double bad:{-1.,65537.,std::numeric_limits<double>::infinity(),
                     std::numeric_limits<double>::quiet_NaN()})
    {
        EXPECT(!bound->Resolve(Ref,Role::Host,bad,0.));
        EXPECT(!bound->Resolve(Ref,Role::Host,0.,bad));
    }
    for (unsigned fault=0;fault<13;++fault)
    {
        auto v=Ref;
        switch (fault)
        {
        case 0: v.Frame=42; break;
        case 1: v.ViewKey=0; break;
        case 2: v.ViewKey=8; break;
        case 3: v.Cut=true; break;
        case 4: v.Layout.OutputLeft=41; break;
        case 5: v.Layout.RasterTop=-1; break;
        case 6: v.Layout.RasterX=INT32_MAX; break;
        case 7: v.Layout.RasterY=0; break;
        case 8: v.Layout.SecondaryFraction=0; break;
        case 9: v.Layout.PrimaryMethod=2; break;
        case 10: v.Layout.SecondaryMethod=2; break;
        case 11: v.Layout.AA=6; break;
        case 12: v.FovDegrees=180; break;
        }
        EXPECT(!bound->Resolve(v,Role::Host,0.,0.));
    }
}

static void Unknown()
{
    auto m=Perspective();
    const FBounds b{{0,0,10},{1,1,1}};
    EXPECT(!FScreenCamera(m,0,7,Role::Host).Project(b));
    EXPECT(!FScreenCamera(m,Tick,0,Role::Host).Project(b));
    EXPECT(!FScreenCamera(m,Tick,7,Role(2)).Project(b));
    EXPECT(!FScreenCamera({},Tick,7,Role::Host).Project(b));
    m[2][2]=-.1/99.9;
    m[3][2]=10./99.9;
    const FScreenCamera cam(m,Tick,7,Role::Host);
    EXPECT(cam.Project(b));
    for (double z:{-10.,.05,.1,.2,99.9,100.,200.})
        EXPECT(!cam.Project({{0,0,z},{1,1,.1}}));
    EXPECT(!cam.Project({{0,0,1},{1,1,.1},.9}));
    EXPECT(!cam.Project({b.Center,b.Half,-1.}));
    EXPECT(!cam.Project({b.Center,{0,-1,0}}));
    EXPECT(!cam.Project({b.Center,b.Half,std::numeric_limits<double>::max()}));
    m[0][0]=std::numeric_limits<double>::quiet_NaN();
    EXPECT(!FScreenCamera(m,Tick,7,Role::Host).Project(b));
}

static bool Contains(FPixelBox b,int x,int y)
{
    return x>=b.Left && x<b.Right && y>=b.Top && y<b.Bottom;
}

static void Sweep()
{
    unsigned boxes=0, estimates=0, witnesses=0;
    // A second oracle projects world points in camera coordinates. Rotate
    // across X and Z about a displaced eye, including both near reversal
    // and looking along X. Asymmetric centre, independent horizontal zoom.
    const FPoint eye{115.,-4.,-30.};
    for (double yaw:{0.,1.57,3.12,-.32})
    for (double fov:{.18,1.2,2.9})
    for (double aspect:{.32,1.,4.})
    for (double far:{0.,900.})
    {
        const double c=std::cos(yaw),s=std::sin(yaw);
        const double fx=1./std::tan(.5*fov),fy=fx*aspect;
        const double a=far ? -.1/(far-.1) : 0., d=far ? far*.1/(far-.1) : .1;
        Matrix m{};
        m[0]={c*fx+.17*s,-.11*s,a*s,s};
        m[1]={0.,fy,0.,0.};
        m[2]={-s*fx+.17*c,-.11*c,a*c,c};
        for (int k=0;k<4;++k)
            m[3][k]=(k==2 ? d : 0.)-eye.X*m[0][k]-eye.Y*m[1][k]-eye.Z*m[2][k];
        auto ref=Ref;
        ref.FovDegrees=float(fov*57.29577951308232);
        const FScreenCamera cam(m,Tick,7,Role::Peer);
        for (int i=-10;i<=10;++i)
        for (int j=-5;j<=5;++j)
        {
            const FBounds b{{eye.X+30*s+3*i*c,eye.Y+2*j,eye.Z+30*c-3*i*s},{1.,2.,3.},.25};
            ++boxes;
            const auto u=cam.Project(b);
            const auto bounds=u ? u->Resolve(ref,Role::Peer,0.,0.) : std::nullopt;
            if (u) { EXPECT(bounds); ++estimates; }
            for (int x=-2;x<=2;++x)
            for (int y=-2;y<=2;++y)
            for (int z=-2;z<=2;++z)
            {
                const double dx=b.Center.X-eye.X+x*.625,dy=b.Center.Y-eye.Y+y*1.125;
                const double dz=b.Center.Z-eye.Z+z*1.625,w=s*dx+c*dz;
                const double px=.5+.5*(fx*(c*dx-s*dz)/w+.17);
                const double py=.5-.5*(fy*dy/w-.11);
                if (px<0. || px>=1. || py<0. || py>=1.) continue;
                ++witnesses;
                EXPECT(bounds);
                EXPECT(Contains(bounds->Raster,13+int(px*640),17+int(py*360)));
                EXPECT(Contains(bounds->Output,20+int(px*1000),55+int(py*700)));
            }
        }
    }
    EXPECT(witnesses>100000 && estimates<boxes && estimates>1000);
    std::printf("PASS boxes=%u estimates=%u in-view witnesses=%u camera=%zu bound=%zu estimate=%zu bytes\n",
                boxes,estimates,witnesses,sizeof(FScreenCamera),sizeof(FScreenBounds),sizeof(FScreenEstimate));
}

int main()
{
    Layout();
    Unknown();
    Sweep();
}
