#include "Survey.h"
#include "../../../Source/UnwrittenLands/Landscape/Scarp.h"
#include "../../../Source/UnwrittenLands/Verdant/Terra/GroundFrame.h"
#include <cstdio>

int main()
{
    TerraTest::Survey s(1166);
    assert(s.Digest==0x84a44bd3);
    const auto& f=s.Field;
    const auto bed=[&](double x,double y){return s.Ground(x,y);};
    constexpr int i=3,j=41;
    const double x=(i+Coast::Unit(f.Seed,i,j,985))*(512./144.);
    const double y=(j+Coast::Unit(f.Seed,i,j,986))*(512./144.);
    const auto b=Mosaic::Bedding(f,i,j,x,y,bed);
    assert(b.Width && std::abs(x-11.57705)<.00001 && std::abs(y-148.15931)<.00001);
    const double z=bed(x,y);
    std::printf("site %.17g %.17g %.17g %.17g %.17g %.17g %.17g\n",x,y,z,b.RiseX,b.RiseY,b.Width,b.Height);
    Terra::Ground::Grid<8,144,2,2> g;
    assert(g.Load(f,[&](double u,double v,double& h){h=bed(u,v);return true;},50.));
    for (const auto& p:g.Nodes)
        std::printf("node %.17g %.17g %.17g %.17g %.17g %.17g %.17g %.17g\n",
            p.Z,p.Normal.X,p.Normal.Y,p.Normal.Z,p.Tangent.X,p.Tangent.Y,p.Tangent.Z,p.GB);
    std::printf("camera %.17g %.17g %.17g\n",bed(11.,152.)+1.72,bed(11.,149.)+1.72,bed(25.,0.)+15.);
}
