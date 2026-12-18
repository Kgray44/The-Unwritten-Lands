#include "../Source/UnwrittenLands/CoastSwash.h"
#include "../Source/UnwrittenLands/CoastEstuary.h"
#include <cassert>
#include <cstdio>
using namespace Coast;
int main()
{
    const Plume out{119.,-16.,1.,0.,.232};
    const Plume rain=out.WithRunoff(1.);
    assert(out.WithRunoff(0.).Rate==out.Rate && Plume{}.WithRunoff(1.).Rate==0.);
    assert(std::abs(rain.Rate-.3132)<1.e-10);
    assert(rain.Jet(119.,-16.)>out.Jet(119.,-16.) && rain.Jet(143.,-16.)==0.);
    const auto wet=ShorePoint(119.,-16.,1.,0.,1.,.65,true,1.,.35,rain);
    const auto dry=ShorePoint(119.,-16.,1.,0.,1.,.65,true,1.,.35,out);
    assert(wet.VX>dry.VX && wet.Height!=dry.Height);
    // Once the wave response saturates, stronger flow still spreads
    // sideways offshore. Keep the upstream banks and far water untouched.
    Plume strong=out;
    strong.Rate=.28;
    assert(rain.Jet(122.,-14.)>strong.Jet(122.,-14.));
    assert(rain.Jet(115.,-14.)==strong.Jet(115.,-14.));
    assert(rain.Jet(122.,-4.)==0.);
    assert(out.Jet(119.,-16.)>.8 && out.Jet(119.,0.)==0. && out.Jet(143.,-16.)==0.);
    const Plume turn{0.,0.,0.,1.,.232};
    assert(std::abs(turn.Jet(-1.,5.)-out.Jet(124.,-15.))<1.e-10);
    double drift=-1.;
    const auto deep=ShorePoint(119.,-16.,1.,6.,1.,.65,true,1.,0.,out,&drift);
    assert(deep.Wet && drift==0.);
    int gaps=0,filled=0,changed=0,exposed=0,breaks=0;
    for (double gain : {0.,.55,1.,2.})
    for (int i=0;i<720;++i)
    {
        double t=i/30.;
        const auto sea=ShorePoint(119.,-16.,t,0.,gain,.65,true,1.,.35,out);
        const auto base=ShorePoint(119.,-16.,t,0.,gain,.65,true,1.,.35);
        const auto measured=ShorePoint(119.,-16.,t,0.,gain,.65,true,1.,.35,out,&drift);
        assert(measured.Height==sea.Height && measured.VX==sea.VX && measured.VZ==sea.VZ);
        assert(drift>=0. && drift<=.48 && (!sea.Wet ? drift==0. : drift>0.));
        assert(std::abs(measured.VX-base.VX-drift)<1.e-12 && measured.VY==base.VY);
        changed+=std::abs(sea.Height-base.Height)>.01;
        const auto far=ShorePoint(119.,0.,t,0.,gain,.65,true,1.,.35,out);
        const auto untouched=ShorePoint(119.,0.,t,0.,gain,.65,true,1.,.35);
        assert(far.Height==untouched.Height && far.VX==untouched.VX);
        for (int k=-80;k<=155;k+=2)
        {
            double d=.01*k,x=119.+d/.075;
            double z=std::min(std::max(0.,-d-.24),-d-.035);
            const double rise=.03;
            const double wave=Runup(x,-16.,t,d,gain);
            const double crest=out.Crest(x,-16.,t,wave,gain);
            const double top=z+TidalShift(d,z,rise,crest);
            const double old=z+MouthShift(d,z,rise,wave);
            const double bed=z-.22;
            assert(std::isfinite(top));
            if (d<=-.69) assert(std::abs(top-z-rise)<1.e-6);
            if (d>=1.25) assert(std::abs(top-crest+.035)<1.e-6);
            if (std::max(old,wave)<=bed) ++gaps;
            if (std::max(top,crest)<=bed) ++filled;
            if (d<=.46) assert(SwellClearance(d)==0.);
            if (d>=1.25)
            {
                const auto surface=ShorePoint(x,-16.,t,d,gain,.65,true,1.,.35,out);
                exposed+=top>surface.Height;
                breaks+=top-SwellClearance(d)>surface.Height;
            }
        }
    }
    std::printf("Plume disconnected before=%d after=%d changed=%d\n",gaps,filled,changed);
    assert(gaps>0 && filled==0 && changed>100);
    std::printf("Offshore exposures before=%d after=%d\n",exposed,breaks);
    assert(exposed>0 && breaks==0);
}
