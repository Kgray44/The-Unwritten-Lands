// Offline 034 Windward fir placement. Only the shared project math headers are needed.
// Print 12 route heights at 4 m intervals then trunk X,Y,Z, scale X,Y,Z (m, unitless).
#include "../../../../Source/UnwrittenLands/CoastRill.h"
#include "../../../../Source/UnwrittenLands/Habitat.h"
#include <cstdio>
#include <vector>

int main()
{
    const Coast::Field field{1166u,512.,84.};
    const double step=field.Radius/128., cell=3.65;
    std::vector<double> heights(257*257);
    for (int k=0;k<257*257;++k)
        heights[k]=100.*Coast::TerrainHeight(field,3,(k%257-128)*step,(k/257-128)*step);
    auto z=[&](int k){return heights.at(k);};
    Coast::Rill creek;
    creek.Build(field,Coast::TraceCreek(field,3,true,z),z);
    if (creek.Count!=152) return 1;
    // Route camera uses the original height lattice as a proxy. Never use it for gameplay.
    for (int i=0;i<12;++i)
        std::printf("%.8f%s",z(128*257+128+i)*.01,i==11?"\n":" ");

    auto onBank=[&](double x,double y,double scale)
    {
        const double r=196.+128.*scale;
        for (int k=1;k<creek.Count;++k)
        {
            const auto& a=creek.Path[k-1];
            const auto& b=creek.Path[k];
            const double dx=b.X*100.-a.X*100.,dy=b.Y*100.-a.Y*100.;
            const double u=x*100.-a.X*100.,v=y*100.-a.Y*100.;
            const double t=std::clamp((u*dx+v*dy)/std::max(.001,dx*dx+dy*dy),0.,1.);
            if ((u-dx*t)*(u-dx*t)+(v-dy*t)*(v-dy*t)<r*r) return true;
        }
        return false;
    };

    int candidates=0,kept=0;
    const int n=std::min(360,int(field.Radius/cell));
    for (int j=-n;j<n;++j)
    for (int i=-n;i<n;++i)
    {
        auto randAt=[&](int salt){return Coast::Unit(field.Seed,i,j,16+salt);};
        const double x=(i+.12+.76*randAt(0))*cell,y=(j+.12+.76*randAt(1))*cell;
        const double d=x*x+y*y;
        if (d>.90*field.Radius*field.Radius || d<36. || (x>0. && std::abs(y)<3.)) continue;
        const double u=x/step+128.,v=y/step+128.;
        const int k=int(v)*257+int(u);
        const double a=u-int(u),b=v-int(v);
        const double h=a+b<=1. ? z(k)*(1.-a-b)+z(k+1)*a+z(k+257)*b :
            z(k+258)*(a+b-1.)+z(k+1)*(1.-b)+z(k+257)*(1.-a);
        if (h<420.) continue;
        const double slope=std::max(std::abs(z(k+1)-z(k)),std::abs(z(k+257)-z(k)))/(100.*step);
        if (slope>.58) continue;
        const auto patch=Coast::HabitatAt(field,x,y,h*.01,slope);
        if (randAt(2)>.64f*(.014+.16*(1.-patch.Meadow)+1.26*patch.Woods)) continue;
        ++candidates;
        double stature=.87+.31*patch.Woods;
        if (randAt(9)<.16) stature*=.56;
        const double s=stature*(.64+.78*randAt(3));
        if (onBank(x,y,s)) continue;
        ++kept;
        std::printf("%.8f %.8f %.8f %.8f %.8f %.8f\n",x,y,(h-2.*s)*.01,s,
                    s*(.83+.34*randAt(6)),s*(.78+.44*randAt(7)));
    }
    return (candidates==7381 && kept==7342) ? 0 : 2;
}
