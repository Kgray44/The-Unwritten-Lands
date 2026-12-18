#include "FoamRibbon.h"
#define REQUIRE(expr) do { if (!(expr)) { std::printf("failed %s at %d\n",#expr,__LINE__); return 1; } } while(false)
#include <cstdio>
#include <type_traits>
struct V
{
    double X,Y,Z;
    V operator+(V p) const {return {X+p.X,Y+p.Y,Z+p.Z};}
    V operator-(V p) const {return {X-p.X,Y-p.Y,Z-p.Z};}
    V operator*(double k) const {return {X*k,Y*k,Z*k};}
    double Size2D() const {return std::sqrt(X*X+Y*Y);}
};
using History=Coast::FoamRibbon<V>;
static_assert(std::is_trivially_copyable_v<History> && sizeof(History)<=336);

static V arc(double t)
{
    // Quarter-turn around a 12 cm leg, 60 cm/s with a downward slope.
    return {12.*std::cos(5.*t),12.*std::sin(5.*t),7.-8.*t};
}

int main()
{
    double peak=0.,heading=0.;
    for (int rate : {24,30,60,120,240})
    {
        History line,curve;
        double dt=1./rate;
        V a{},dir{};
        // The last fragment must remain visible even immediately after a
        // wrap. A single 24 Hz frame can span more than a full short trail.
        for (double speed : {184.,240.,410.})
        for (double size : {.86,1.25,3.4})
        {
            History jet;
            const double reach=3.*(.93+.12)*2.1*size;
            for (int i=1;i<=rate*3;++i)
            {
                const double t=i*dt;
                const V tip{speed*t,0.,0.};
                jet.Carry({speed*(t-dt),0.,0.},tip,t,dt,size);
                if (t<.2) continue;
                REQUIRE(jet.Locate(tip,t,reach,a,dir)==1.);
                REQUIRE(std::abs(a.X-(tip.X-reach))<1.e-6);
            }
        }
        for(int i=1;i<=rate*3;++i)
        {
            double t=i*dt;
            line.Carry({60.*(t-dt),0,0},{60.*t,0,0},t,dt,1.8);
            curve.Carry(arc(t-dt),arc(t),t,dt,1.8);
            if (i<rate) continue;
            for(double s : {1.25,3.75,6.5})
            {
                V tip{60.*t,0,0};
                REQUIRE(line.Locate(tip,t,s,a,dir)==1.);
                REQUIRE(std::abs(a.X-(tip.X-s))<1.e-6 && std::abs(dir.X-1.)<1.e-6);
                REQUIRE(curve.Locate(arc(t),t,s,a,dir)==1.);
                const auto ref=arc(t-s/60.);
                peak=std::max(peak,(a-ref).Size2D());
                REQUIRE(std::abs(a.Z-ref.Z)<.01);
                double cosAngle=(dir.X*(-ref.Y)+dir.Y*ref.X)/(dir.Size2D()*12.);
                REQUIRE(std::isfinite(cosAngle));
                heading=std::max(heading,std::acos(std::clamp(cosAngle,-1.,1.))*57.2957795);
                REQUIRE(a.Size2D()>11.86);
            }
        }
        REQUIRE(curve.Count==History::Limit && !curve.Locate(arc(3.),4.,4.,a,dir));
        REQUIRE(!curve.Locate(arc(3.),3.,18.,a,dir));
        History swap=curve;
        curve.Carry(arc(3.),{3000,4000,0},3.02,.02,1.8);
        REQUIRE(!curve.Locate({3000,4000,0},3.02,1.,a,dir));
        REQUIRE(swap.Locate(arc(3.),3.,1.,a,dir)==1.);
        History fresh;
        REQUIRE(!fresh.Locate({0,0,0},0.,1.,a,dir));
        fresh.Carry({0,0,0},{1,0,0},.02,.02,1.);
        REQUIRE(!fresh.Locate({1,0,0},.02,2.,a,dir));
        fresh.Carry({1,0,0},{1,0,0},.52,.5,1.);
        REQUIRE(!fresh.Locate({1,0,0},.52,.6,a,dir));
    }
    std::printf("max bend error %.5f cm, heading %.3f deg, bytes per 48 %zu\n",peak,heading,sizeof(History)*48);
    REQUIRE(peak<.14 && heading<9.);
}
