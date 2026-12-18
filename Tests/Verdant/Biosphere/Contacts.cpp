// Feed authored per-species feet from Assets.py, all available detail levels.
// Check against the same v7 triangles as Survey, including the refined bed.
#include "WindwardFixture.h"
#include <iostream>
#include <string>

using namespace Verdant::Biosphere;
int main()
{
    Fixture terrain(1166);
    std::array<std::vector<std::array<double,3>>,SpeciesCount> feet;
    std::string name;
    double x,y,z;
    while (std::cin>>name>>x>>y>>z)
    {
        int k=0;
        while (k<SpeciesCount && name!=Library[k].Name) ++k;
        assert(k<SpeciesCount && std::hypot(x,y)<=Library[k].Pad*100.);
        feet[k].push_back({x*.01,y*.01,z*.01});
    }
    assert(std::cin.eof());
    for (auto& bases:feet) assert(!bases.empty());
    int planted=0,loose=0,vertices=0;
    double worst=-1.;
    for (int j=-3;j<3;++j)
    for (int i=-2;i<6;++i)
    {
        Tile tile;
        assert(Prepare({terrain.Field,7,i,j,1,1},Landscape{terrain,terrain},tile)==Status::Ready);
        for (const auto& p:tile.Plants())
        {
            const double angle=p.YawDegrees*.017453292519943295,c=std::cos(angle),s=std::sin(angle);
            const double nz=1./std::hypot(1.,p.East,p.North),nx=-p.East*nz,ny=-p.North*nz;
            const double dot=c*nx+s*ny,len=std::sqrt(1.-dot*dot);
            double gap=-1.;
            for (auto [u,v,w]:feet[int(p.Kind)])
            {
                // Orthonormal MakeFromZX basis. Keep bearing in the fitted plane.
                const double a=u*p.Scale/len,b=v*p.Scale/len,h=w*p.Height-a*dot;
                const double px=p.X+a*c-b*nz*s+h*nx;
                const double py=p.Y+a*s+b*nz*c+h*ny;
                const double pz=p.Z+b*(nx*s-ny*c)+h*nz;
                gap=std::max(gap,pz-terrain.Ground(px,py));
                ++vertices;
            }
            ++planted;
            if (gap>0.) ++loose;
            worst=std::max(worst,gap);
        }
    }
    std::printf("contact_probes=%d rooted=%d loose=%d worst_mm=%.3f\n",vertices,planted,loose,worst*1000.);
    return planted>0 && !loose ? 0 : 1;
}
