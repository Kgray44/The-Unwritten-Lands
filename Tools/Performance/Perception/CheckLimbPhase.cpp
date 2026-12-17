// 074 O11.6 portable regression. Synthetic post-filter slip in m/s.
// CoastWake is production math. Pose updates and material lanes are fixtures.
#include "../../../Source/UnwrittenLands/CoastWake.h"
#include <array>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace
{
void Check(bool ok,int line)
{
    if (!ok) { std::fprintf(stderr,"FAIL limb phase at line %d\n",line); std::exit(1); }
}
#define EXPECT(expr) Check(bool(expr),__LINE__)
bool Near(double a,double b) { return std::abs(a-b)<1.e-11; }

struct Contact
{
    double weight{},x{},y{};
    bool operator==(const Contact&) const = default;
};
using Pair=std::array<Contact,2>;
struct Track
{
    double stamp=-1.;
    Pair prior{};
    std::array<Coast::WakePhase,2> phase{};

    // Shore.cpp:268-298. Advancing the phase precedes even a deferred pose.
    void Tick(double now,const Pair* pose=nullptr)
    {
        if (stamp>=0.)
            for (std::size_t i=0;i<prior.size();++i)
                if (prior[i].weight>.001)
                    phase[i].Advance(now-stamp,std::hypot(prior[i].x,prior[i].y));
        stamp=now;
        if (pose) prior=*pose;
    }

    void OutOfRange()
    {
        for (auto& foot:prior) foot.weight=0.;
        stamp=-1.;
    }
};

constexpr Contact Still{1.,.59,0.};
constexpr Pair Both{Still,Still};

void History()
{
    Track full;
    full.Tick(0.,&Both);
    const Pair changed{Contact{1.,-3.,4.},Contact{.001,7.,0.}};
    full.Tick(.125,&changed);
    EXPECT(Near(full.phase[0].Angle,.125*2.939));
    const Track snapshot=full;
    const Pair reverse{Contact{1.,3.,-4.},Contact{.5,0.,0.}};
    const Pair dry{};
    struct Sample { double time; const Pair* pose; };
    // A null pose updates the clock while retaining the previous sample.
    const std::array<Sample,5> history{{
        {.175,nullptr},{.25,&reverse},{.375,&dry},{.5625,&Both},{.6875,nullptr}
    }};
    for (const auto& s:history) full.Tick(s.time,s.pose);
    Track resumed=snapshot;
    for (const auto& s:history) resumed.Tick(s.time,s.pose);
    EXPECT(full.stamp==resumed.stamp && full.prior==resumed.prior);
    for (std::size_t i=0;i<2;++i) EXPECT(full.phase[i].Angle==resumed.phase[i].Angle);
    // Opposite directions at equal speed advance equally. The second foot
    // stops at exactly .001 weight, then advances at the zero-slip base rate.
    EXPECT(Near(full.phase[0].Angle,.25*2.939+.25*10.1));
    EXPECT(Near(full.phase[1].Angle,.25*2.939+.125*1.7));

    Track endpoint=snapshot;
    endpoint.Tick(.6875,&Both);
    EXPECT(endpoint.prior==full.prior && endpoint.stamp==full.stamp);
    EXPECT(!Near(endpoint.phase[0].Angle,full.phase[0].Angle));
    EXPECT(!Near(endpoint.phase[1].Angle,full.phase[1].Angle));
}

void Discontinuities()
{
    Track one;
    one.Tick(0.,&Both);
    Track four=one;
    one.Tick(1.); // camera absent for intervening callbacks
    for (int i=1;i<=4;++i) four.Tick(.25*i);
    EXPECT(Near(one.phase[0].Angle,.73475));
    EXPECT(Near(four.phase[0].Angle,2.939));
    one.Tick(1.);
    one.Tick(.875);
    EXPECT(Near(one.phase[0].Angle,.73475));
    one.Tick(1.); // the timestamp moved back, so this interval is counted again
    EXPECT(Near(one.phase[0].Angle,.375*2.939));
    one.OutOfRange();
    one.Tick(10.,&Both);
    EXPECT(Near(one.phase[0].Angle,.375*2.939));
    one.Tick(10.125);
    EXPECT(Near(one.phase[0].Angle,.5*2.939));
    auto p=one.phase[0];
    p.Advance(std::numeric_limits<double>::infinity(),1.);
    p.Advance(.1,std::numeric_limits<double>::quiet_NaN());
    EXPECT(p.Angle==one.phase[0].Angle);
}

void Publication()
{
    constexpr double period=Coast::WakePhase::Period;
    Coast::WakePhase p{period-.02};
    const float before=static_cast<float>(p.Angle);
    p.Advance(.01,1.);
    const float after=static_cast<float>(p.Angle);
    EXPECT(Near(p.Angle,.018));
    EXPECT(std::abs(std::remainder(double(after)-before,period)-.038)<.00004);
    for (double f:{1.,1.61,2.3,.79,.98,1.86})
    {
        const float factor=static_cast<float>(f);
        EXPECT(std::abs(std::sin(factor*before)-std::sin(f*(period-.02)))<.00025);
        EXPECT(std::abs(std::sin(factor*after)-std::sin(f*(period+.018)))<.00025);
    }

    // Dense RGB lanes in one water material. A surviving foot keeps its
    // own phase even when a dry predecessor shifts it across a pin boundary.
    std::array<Track,4> tracks{};
    for (std::size_t i=0;i<tracks.size();++i)
    {
        tracks[i].Tick(0.,&Both);
        tracks[i].Tick(.05*static_cast<double>(i+1));
    }
    const auto publish=[&] {
        std::array<std::array<float,3>,3> pins{};
        std::size_t slot=0;
        for (const auto& t:tracks)
            for (std::size_t i=0;i<2;++i)
                if (t.prior[i].weight>.001)
                {
                    pins[slot/3][slot%3]=static_cast<float>(t.phase[i].Angle);
                    ++slot;
                }
        return pins;
    };
    const auto all=publish();
    tracks[0].prior[0].weight=0.;
    const auto shifted=publish();
    EXPECT(all[1][0]==shifted[0][2] && all[2][0]==shifted[1][2]);
    EXPECT(all[2][1]>0.f && all[2][1]==shifted[2][0] && shifted[2][1]==0.f);
}
}

int main()
{
    History();
    Discontinuities();
    Publication();
    std::puts("PASS synthetic limb history, capped gaps, rewind, float wrap and remapping");
}
