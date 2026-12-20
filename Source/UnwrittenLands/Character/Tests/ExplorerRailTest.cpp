#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerDrape.h"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace ExplorerDrape;
constexpr int W=Cloth::W,N=Cloth::N;
struct Result
{
    int hits=0,flips=0,samples=0;
    float worst=0.f,step=0.f,gap=100.f;
    void Test(const Cloth::Grid& grid,const RailContact& boat)
    {
        for (int k=W;k<N;++k)
        {
            const Point p=grid[k],d=p-boat.Origin;
            assert(std::isfinite(p.Square()) && p.Square()<90000.f);
            const double t=std::abs(d.Dot(boat.Ahead))/234.;
            const double z=d.Dot(boat.Up);
            const double tip=t*t*t*t;
            const double keel=.020*t*t+.075*tip+.31*tip*tip;
            const double rim=.42+.21*tip;
            const double h=t<1. ? std::clamp((z*.01+.31-keel)/(rim-keel),0.,1.) : 0.;
            const double r=(.0045+.46*(1.-std::pow(t,2.55)))*.98954*std::sqrt(1.-std::pow(1.-h,3.))*100.-3.2;
            if (z<=13.+21.*tip)
            {
                ++samples;
                const float clearance=float(r-std::abs(d.Dot(boat.Across)));
                gap=std::min(gap,clearance);
                if (clearance<0.f) { ++hits; worst=std::max(worst,-clearance); }
            }
            if (k%W && k>W)
            {
                const Point a=grid[k-W-1],b=grid[k-W],c=grid[k-1];
                const float u=(b.y-a.y)*(Cloth::Height(a)-Cloth::Height(c))-
                    (a.y-c.y)*(Cloth::Height(b)-Cloth::Height(a));
                const float v=(p.y-c.y)*(Cloth::Height(b)-Cloth::Height(p))+
                    (p.y-b.y)*(Cloth::Height(p)-Cloth::Height(c));
                if (u<0 || v<0) ++flips;
            }
        }
    }
};
static int Trial(bool worn)
{
    Result results[2]{};
    int cases=0;
    for(float seat:{-82.f,0.f,82.f})
    for(float wet:{0.f,1.f})
    for(float gust:{-700.f,0.f,700.f})
    {
        ++cases;
        Cloth pair[2];
        for (auto& cloth:pair) cloth.Fit(112,83,wet);
        Frame f;
        f.Floor=-66.f;
        f.Pack=worn;
        f.Boots=true;
        f.Hips={-4,0,-51.5f};
        f.Knees[0]={38,-14,-55}; f.Knees[1]={40,14,-55};
        f.Ankles[0]={47,-16,-86}; f.Ankles[1]={52,16,-86};
        f.FitBoot(0,{60,-16,-90}); f.FitBoot(1,{63,16,-90});
        f.Wind={-270.f,gust,20.f};
        f.Gust=.61f;
        f.HemGust=.85f;
        for (int j=0;j<180;++j)
        {
            const float s=j*.041f;
            const float yaw=0.f,roll=.13f*std::cos(s),pitch=.055f*std::sin(2.f*s);
            f.YawRate=.45f*std::sin(s);
            Frame::Arms arms={Point{-2,-18,-6},Point{18,-24,-32},Point{32,-14,-24},
                              Point{-2,18,-6},Point{20,30,-25},Point{36,22,-14}};
            f.FitSleeves(arms,arms,1.f);
            f.FollowSleeves(Cloth::Step,!j);
            f.SeamSin=std::sin(.28f*std::sin(s)); f.SeamCos=std::cos(.28f*std::sin(s));
            f.Velocity={175.f,44.f*std::cos(s),22.f*std::sin(s)};
            Point forward{std::cos(yaw)*std::cos(pitch),std::sin(yaw)*std::cos(pitch),std::sin(pitch)};
            Point right{-std::sin(yaw),std::cos(yaw),0};
            right=right*std::cos(roll)+forward.Cross(right)*std::sin(roll);
            RailContact boat;
            boat.Fit({-4.f,4.f*std::sin(s),f.Floor},forward,right,forward.Cross(right),seat);
            for(int mode=0;mode<2;++mode)
            {
                auto& cloth=pair[mode];
                auto& result=results[mode];
                const auto prev=cloth.Position;
                f.Rail=mode ? boat : RailContact{};
                cloth.Advance(f,!j);
                result.Test(cloth.Position,boat);
                if (j) for (int k=W;k<N;++k)
                    result.step=std::max(result.step,std::sqrt((cloth.Position[k]-prev[k]).Square()));
                if (j%8==0)
                {
                    const auto before=cloth.Position;
                    Cloth::Grid shown;
                    RailContact moved=boat;
                    moved.Origin.y+=2.f;
                    if (mode) f.Rail=moved;
                    cloth.BetweenSteps(f,shown);
                    assert(!std::memcmp(before.data(),cloth.Position.data(),sizeof(before)));
                    result.Test(shown,moved);
                }
            }
        }
        f.Rail.Active=false;
        f.Floor=-170.f;
        for (int j=0;j<30;++j) pair[1].Advance(f);
        assert(std::isfinite(pair[1].Position[N-1].Square()));
    }
    std::printf("pack=%d\n",int(worn));
    for (const auto& r:results) std::printf("cases=%d sampled=%d hits=%d max=%.3f clearance=%.3f step=%.3f flips=%d\n",
        cases,r.samples,r.hits,r.worst,r.gap,r.step,r.flips);
    if (!results[0].hits || !results[1].samples || results[1].hits || results[1].flips) return 1;
    return 0;
}
int main() { return Trial(false) || Trial(true); }
#endif
