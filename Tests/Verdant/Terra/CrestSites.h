#pragma once
#include "ShelfSites.h"
#include "../../../Source/UnwrittenLands/Landscape/Scarp.h"
#include "../../../Source/UnwrittenLands/Verdant/Terra/Crest.h"

namespace TerraTest
{
// Upland is outside the bank and shingle envelopes. Replay the stock
// groups and allow every eligible Scarp even if the global cap wins.
struct Faces
{
    Terra::Crest::Masks Masks;
    std::vector<Terra::Outcrop::Disk> Sites;
    int Trees=0,Roots=0,Rocks=0,Scarps=0;
    explicit Faces(const Survey& s)
    {
        using namespace Terra::Crest;
        Sites=ShelfSites(s,[](double x,double y,double r)
        {
            return x>37.-r && x<83.+r && y>-123.-r && y< -72.+r;
        },Trees);
        for (int i=0;i<Trees;++i) Masks.Add(Sites[i].X,Sites[i].Y,Sites[i].Radius);
        Roots=Masks.Count;
        for (size_t i=Trees;i<Sites.size();++i) Masks.Add(Sites[i].X,Sites[i].Y,Sites[i].Radius);
        Rocks=Masks.Count-Roots;
        const auto& f=s.Field;
        const double pitch=f.Radius/144.;
        for (int j=-34;j<=-23;++j)
        for (int i=11;i<=22;++i)
        {
            const double x=(i+Coast::Unit(f.Seed,i,j,985))*pitch;
            const double y=(j+Coast::Unit(f.Seed,i,j,986))*pitch;
            const auto b=Mosaic::Bedding(f,i,j,x,y,[&](double u,double v){return s.Ground(u,v);});
            if (!b.Width) continue;
            assert(s.ToCourse(x,y)>50.);
            const double reach=std::hypot(1.61*b.Width,.96*b.Height)+.17;
            bool occupied=false;
            for (int k=0;k<int(Sites.size());++k)
            {
                const auto& p=Sites[k];
                if (std::hypot(x-p.X,y-p.Y)<reach+(k<Trees?.25:p.Radius-.20)) occupied=true;
            }
            if (!occupied) Masks.Add(x,y,reach);
        }
        Scarps=Masks.Count-Roots-Rocks;
        assert(Masks.Valid);
    }
};
}
