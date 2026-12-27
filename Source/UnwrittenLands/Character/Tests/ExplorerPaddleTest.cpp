// Real signed Driftwood cues, synthetic two-link inversion. No boat simulation.
#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerPaddle.h"
#include "../../Driftwood/Hydrostatics.h"
#include <cassert>
#include <cstdio>
#include <limits>

struct V
{
    double x,y,z;
    V operator+(V a) const { return {x+a.x,y+a.y,z+a.z}; }
    V operator-(V a) const { return {x-a.x,y-a.y,z-a.z}; }
    V operator*(double t) const { return {x*t,y*t,z*t}; }
    double operator|(V a) const { return x*a.x+y*a.y+z*a.z; }
    V operator^(V a) const { return {y*a.z-z*a.y,z*a.x-x*a.z,x*a.y-y*a.x}; }
    double Size() const { return std::sqrt(*this|*this); }
};

int main()
{
    using namespace ExplorerPaddle;
    assert(Signed(std::numeric_limits<double>::quiet_NaN())==0.);
    int pairs=0,missed=0;
    double peak=0.,residual=0.,bias=0.;
    for (int fps:{24,30,60,90,120})
    {
        for (int i=0;i<fps*Driftwood::Stroke::Exchange;++i)
        {
            Driftwood::Stroke r,l;
            r.age=l.age=double(i)/fps;
            r.side=l.previousSide=1;
            l.side=r.previousSide=-1;
            const auto gap=[](const Driftwood::Stroke& s)
            {
                const auto h=s.hand(true)-s.hand(false);
                return (h-s.shaft()*h.dot(s.shaft())).length()*100.;
            };
            for (bool right:{true,false})
            {
                const Exchange a(right,r.handSide(),r.body().open,gap(r));
                const Exchange b(!right,l.handSide(),l.body().open,gap(l));
                // Negative control only. Discarding the release sign must trip this check.
                const Exchange unsignedCue(!right,l.handSide(),std::max(0.,l.body().open),gap(l));
                assert(std::abs(a.Lower-b.Lower)+std::abs(a.Slide-b.Slide)+std::abs(a.Relax-b.Relax)<1.e-8);
                if (std::abs(a.Slide-unsignedCue.Slide)+std::abs(a.Relax-unsignedCue.Relax)>.001) ++missed;
                bias=std::max(bias,std::abs(a.Slide-unsignedCue.Slide));
                ++pairs;
            }
        }
        // Worst-case: pole reverses in a frame while the grip is fixed.
        const V wrist{38.,0.,0.},pole{0.,-1.,0.};
        ExplorerSeat::Reach circle;
        assert(circle.Solve(31.,27.,wrist.Size()));
        V last{circle.Along,circle.Height,0.};
        for (int i=0;i<fps;++i)
        {
            const V p=Bend(pole,last,wrist,31.,27.,1./fps,1.);
            const V mirror=Bend(V{0.,1.,0.},V{last.x,-last.y,last.z},wrist,31.,27.,1./fps,-1.);
            assert((mirror-V{p.x,-p.y,p.z}).Size()<1.e-6);
            const V elbow=V{circle.Along,0.,0.}+p*circle.Height;
            residual=std::max(residual,std::abs((elbow-wrist).Size()-27.)+std::abs(elbow.Size()-31.));
            peak=std::max(peak,(elbow-last).Size());
            assert((elbow-last).Size()<=340./fps+1.e-6);
            last=elbow;
        }
        assert(std::abs(last.y+circle.Height)<1.e-6);
        assert((Bend(pole,last,wrist,31.,27.,.11,1.)-pole).Size()==0.);
    }
    assert(missed>0 && bias>.1 && residual<1.e-6);
    Driftwood::Stroke reverse;
    reverse.age=.2;
    reverse.direction=-1;
    assert(Signed(reverse.body().wind)<-.9);
    std::printf("exchanges=%d unsigned_control_asymmetries=%d control_slide_bias=%.3f signed_asymmetries=0 inverted_pole_peak_cm=%.4f link_error_cm=%.8f\n",
        pairs,missed,bias,peak,residual);
}
#endif
