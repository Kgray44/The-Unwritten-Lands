#include "../Source/UnwrittenLands/CoastSwell.h"
#include <cassert>
#include <cstdio>
#include <limits>

int main()
{
    using namespace Coast;
    double bound=0.;
    for (const auto& w: Swells) bound+=std::hypot(w.KX,w.KY)*2.*w.Amplitude;
    assert(bound<.23);
    bound=0.;
    for (const auto& w: Spectrum) bound+=std::hypot(w.KX,w.KY)*2.*w.Amplitude*.76;
    assert(bound<.46);
    assert(!AtPoint(0,0,1,-.01).Wet && !AtPoint(0,0,1,0).Wet);
    assert(!AtPoint(0,0,std::numeric_limits<double>::quiet_NaN(),6.).Wet);
    const auto flat=AtPoint(3.,4.,57.,3.,0.);
    assert(flat.Wet && flat.Height==0. && flat.VZ==0. && flat.SlopeX==0.);
    double maximum=0., slopeError=0., speedError=0.;
    int count=0;
    for (bool spread : {false,true})
    for (double gain : {0.,.4,1.,2.,3.})
    for (double depth : {.01,.25,1.,2.,4.,12.,200.})
    for (int i=0;i<250;++i)
    {
        const double x=i*3.73-530., y=i*-2.87+352., t=i*.37, dt=.0001;
        auto s=AtPoint(x,y,t,depth,gain,1.,spread);
        assert(s.Wet && std::abs(s.Height)<depth && std::abs(s.Height)<=1.16);
        auto p=Surface(x-s.OffsetX,y-s.OffsetY,t,depth,gain,1.,spread);
        maximum=std::max(maximum,std::abs(p.Height-s.Height));
        auto z=[&](double a,double b){return AtPoint(a,b,t,depth,gain,1.,spread).Height;};
        slopeError=std::max({slopeError,std::abs(s.SlopeX-(z(x+dt,y)-z(x-dt,y))/(2.*dt)),
                            std::abs(s.SlopeY-(z(x,y+dt)-z(x,y-dt))/(2.*dt))});
        auto a=Surface(x-s.OffsetX,y-s.OffsetY,t-dt,depth,gain,1.,spread);
        auto b=Surface(x-s.OffsetX,y-s.OffsetY,t+dt,depth,gain,1.,spread);
        speedError=std::max({speedError,std::abs(s.VZ-(b.Height-a.Height)/(2.*dt)),
                             std::abs(s.VX-(b.OffsetX-a.OffsetX)/(2.*dt)),
                             std::abs(s.VY-(b.OffsetY-a.OffsetY)/(2.*dt))});
        ++count;
    }
    std::printf("samples=%d bound=%g inversion_m=%g slope_error=%g velocity_error_mps=%g\n",
                count,bound,maximum,slopeError,speedError);
    assert(maximum<1.e-6 && slopeError<1.e-5 && speedError<1.e-5);
}
