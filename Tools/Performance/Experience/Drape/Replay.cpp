// C++17. Generated headers come only from the reviewed source in Trial.py.
#include "DrapeOriginal.h"
#include "DrapePacked.h"
#include "DrapePrefix.h"
#include "DrapeBoth.h"
#include "DrapeLimits.h"
#include "DrapeCombined.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>

using Original::Frame;
using Original::Point;
using Original::Cloth;
constexpr int Steps=360, LegacyRoutes=5;
#if defined(UL_TRIAL_BOOTS)
constexpr int Routes=LegacyRoutes+1;
#else
constexpr int Routes=LegacyRoutes;
#endif
using Sequence=std::array<Frame,Steps>;

static void require(bool ok, int step, const char* field)
{
    if (!ok)
    {
        std::fprintf(stderr,"Mismatch at %d in %s\n",step,field);
        std::exit(1);
    }
}

#if defined(UL_TRIAL_BOOTS)
// Shoulder-local, synthetic forward sprint. At each crest one folded leg
// reaches ExplorerGustTest's horizontal shin while the other extends.
static void sprint(Frame& f, float stride)
{
    f.Boots=true;
    f.Velocity={760.f,0.f,0.f};
    f.YawRate=0.f;
    for (int side=0;side<2;++side)
    {
        const float sign=side ? 1.f : -1.f;
        const float lift=.5f+.5f*sign*stride;
        f.Knees[side]={8.f-16.f*lift,9.f*sign,-92.f+8.f*lift};
        f.Ankles[side]={16.f-69.f*lift,9.f*sign,-135.f+55.f*lift};
        f.FitBoot(side,f.Ankles[side]+Point{12.f-20.f*lift,0.f,-12.f});
    }
}

template<class A> static void bootContact()
{
    for (float sign : {-1.f,1.f})
    {
        Frame f;
        sprint(f,sign);
        const float y=sign*9.f;
        Point calf={-40.f,y,-80.f}, heel={-52.f,y,-83.f}, toe={-47.f,y,-96.f};
        Point control=heel;
        A::Project(calf,f);
        A::Project(heel,f);
        A::Project(toe,f);
        // Change only the boot flag, leaving the same geometry and no shirt.
        f.Boots=false;
        A::Project(control,f);
        require(calf.x<=-66.f && heel.x<=-66.f && toe.x<=-73.f && control.x>heel.x,
                -1,"folded boot contact");
    }
}
#endif

// Stand, run, wet turns, changing tide under pack, gusts with shoulder lift.
static void sequence(int route, Sequence& frames)
{
    Frame f;
#if defined(UL_TRIAL_TUNIC)
    // Fixed, synthetic contact field in the shoulder frame. The same
    // immutable fixture remains alive for all five solver comparisons.
    static const Original::Tunic Shirt=[] {
        Original::Tunic Surface{};
        Surface.Clear();
        for (int i=-12;i<=12;++i)
            for (int j=0;j<=24;++j)
                Surface.Include(-15.f-.2f*j+.04f*i*i,2.f*i,-3.f*j,j<8);
        Surface.Finish();
        return Surface;
    }();
    f.Shirt=route>=2 ? &Shirt : nullptr;
    f.Aerodynamics=route!=1;
#endif
    Frame::Arms previous{};
    for (int i=0;i<Steps;++i)
    {
        const float t=i*Cloth::Step;
        const float wave=std::sin(7*t), stride=std::sin(13*t);
        const float run=route ? stride : 0.f;
        f.Pack=route==3;
        f.RearEase=route==4 ? (i<180 ? .3f : 1.f) : 0.f;
        f.Hips={2*run,4*run,-50+3*run};
        f.Floor=-148+8*run;
        f.Sea=route==3 ? -90+45*wave : -500;
        f.Rain=route>=2 ? .94f : 0.f;
        f.Dry=.01f+.01f*wave;
        f.YawRate=route>=2 ? 6*wave : 0.f;
        f.ShoulderTilt=3*run;
        if (route) f.Velocity={410+60*run,128*wave,53*stride};
        if (route>=2)
        {
            f.Current={12,74*wave,3};
            f.Wind={-750*wave,680+680*run,60};
            f.Gust=.5f+.5f*wave;
            f.HemGust=.5f-.5f*stride;
        }
        Frame::Arms arms{};
        for (int side=0;side<2;++side)
        {
            const float sign=side==0 ? -1.f : 1.f;
            const float lift=route==4 ? 23+22*wave : 0.f;
            f.Knees[side]={15*run*sign,11*sign,-92};
            f.Ankles[side]={-24*run*sign,11*sign,-135+7*run};
            arms[3*side]={-2,17*sign,-6};
            arms[3*side+1]={-12+12*run*sign,25*sign,-34+lift};
            arms[3*side+2]=arms[3*side+1]+Point{20,3*sign,-15+lift};
        }
#if defined(UL_TRIAL_BOOTS)
        if (route==LegacyRoutes) sprint(f,stride);
#endif
        f.FitSleeves(i ? previous : arms, arms, i%2 ? .5f : 1.f);
        f.FollowSleeves(Cloth::Step,i==0);
        previous=arms;
        frames[i]=f;
    }
}

template<class A> static void fit(A& c, int route)
{
    c.Fit(112.f+2*route,82.f+2*route,std::min(1.f,route*.25f));
}

template<class A> static void compare(const Cloth& a, const A& b, int step)
{
    require(a.Count==2438 && a.Count==b.Count,step,"Count");
    for (int k=0;k<a.Count;++k)
    {
        const auto& l=a.Threads[k];
        const auto& r=b.Threads[k];
        require(l.a>=0 && l.a<l.b && l.b<Cloth::N && (l.b<Cloth::W)==(k<39),step,"topology");
        require(l.a==r.a && l.b==r.b && std::memcmp(&l.length,&r.length,sizeof(float))==0 &&
                std::memcmp(&l.strength,&r.strength,sizeof(float))==0,step,"link");
#if defined(UL_TRIAL_TUNIC)
        require(std::memcmp(&l.loose,&r.loose,sizeof(float))==0,step,"loose");
#endif
    }
#define CHECK_FIELD(field) require(std::memcmp(&a.field,&b.field,sizeof(a.field))==0,step,#field)
    CHECK_FIELD(Position);
    CHECK_FIELD(Previous);
    CHECK_FIELD(Rest);
    CHECK_FIELD(Moisture);
    CHECK_FIELD(Tether);
    CHECK_FIELD(PinWeights);
    CHECK_FIELD(FittedEase);
#if defined(UL_TRIAL_TUNIC)
    CHECK_FIELD(Wave);
    CHECK_FIELD(AirLoad);
    CHECK_FIELD(TravelPhase);
#endif
#undef CHECK_FIELD
}

template<class A> static void advance(A& c, const Frame& f, int i)
{
    if (i==Steps/2) c.Reset();
    if (i%9==0) c.Expose(f,9.*Cloth::Step);
    c.Advance(f,i==0 || i==Steps/2);
}

static void verify()
{
    static_assert(sizeof(Point)==3*sizeof(float));
#if defined(UL_TRIAL_BOOTS)
    bootContact<Cloth>(); bootContact<Packed::Cloth>(); bootContact<Prefix::Cloth>();
    bootContact<Both::Cloth>(); bootContact<Limits::Cloth>(); bootContact<Combined::Cloth>();
#endif
#if defined(UL_TRIAL_TUNIC)
    static_assert(sizeof(Cloth::Thread)==20 && sizeof(Packed::Cloth::Thread)==16);
#else
    static_assert(sizeof(Cloth::Thread)==16 && sizeof(Packed::Cloth::Thread)==12);
#endif
    static_assert(sizeof(Cloth)-sizeof(Packed::Cloth)==6*Cloth::N*4);
    static_assert(sizeof(Both::Cloth)==sizeof(Packed::Cloth));
    static_assert(sizeof(Prefix::Cloth)==sizeof(Cloth));
    // Six cloth states and several sequences can exceed the default
    // Windows thread stack as the production solver grows.
    struct States
    {
        Cloth OriginalState;
        Packed::Cloth PackedState;
        Prefix::Cloth PrefixState;
        Both::Cloth BothState;
        Limits::Cloth LimitsState;
        Combined::Cloth CombinedState;
    };
    const auto states=std::make_unique<States>();
    auto& [a,b,c,d,e,g]=*states;
    const auto frames=std::make_unique<Sequence>();
    for (int route=0;route<Routes;++route)
    {
        sequence(route,*frames);
        fit(a,route); fit(b,route); fit(c,route); fit(d,route);
        fit(e,route); fit(g,route);
        compare(a,b,-1); compare(a,c,-1); compare(a,d,-1);
        compare(a,e,-1); compare(a,g,-1);
        for (int i=0;i<Steps;++i)
        {
            const auto& f=(*frames)[i];
            advance(a,f,i); advance(b,f,i); advance(c,f,i); advance(d,f,i);
            advance(e,f,i); advance(g,f,i);
            for (const Point p : a.Position)
                require(std::isfinite(p.Square()),i,"finite");
            compare(a,b,i); compare(a,c,i); compare(a,d,i);
            compare(a,e,i); compare(a,g,i);
        }
    }
    std::printf("PASS routes=%d steps=%d links=%d pinned=39 bytes=%zu packed=%zu\n",
                Routes,Steps,a.Count,sizeof(a),sizeof(b));
}

static volatile float sink;
template<class A> static double measure(const Sequence& frames)
{
    A c;
    fit(c,3);
    using Clock=std::chrono::steady_clock;
    const auto start=Clock::now();
    for (int i=0;i<Steps;++i) advance(c,frames[i],i);
    const auto end=Clock::now();
    float result=0;
    for (const Point p : c.Position) result+=p.Square();
    sink=result;
    return std::chrono::duration<double,std::micro>(end-start).count()/Steps;
}

int main(int argc, char** argv)
{
    if (argc!=2) return 2;
    verify();
    if (std::strcmp(argv[1],"verify")==0) return 0;
    if (std::strcmp(argv[1],"pairs")!=0) return 2;
    const auto data=std::make_unique<Sequence>();
    sequence(3,*data); // Preserve the original timing workload. Sprint is verification only.
    const Sequence& frames=*data;
    using Run=double (*)(const Sequence&);
    Run runs[]={measure<Cloth>,measure<Packed::Cloth>,measure<Prefix::Cloth>,measure<Both::Cloth>,
                measure<Limits::Cloth>,measure<Combined::Cloth>};
    for (Run run : runs) run(frames);
    // Each configuration occupies each position twice. Rotate predecessor too.
    for (int r=0;r<12;++r)
    {
        double times[6]{};
        for (int offset : {0,1,5,2,4,3})
        {
            const int j=(offset+r)%6;
            times[j]=runs[j](frames);
        }
        std::printf("us/step %d %.5f %.5f %.5f %.5f %.5f %.5f\n",r,
                    times[0],times[1],times[2],times[3],times[4],times[5]);
    }
}
