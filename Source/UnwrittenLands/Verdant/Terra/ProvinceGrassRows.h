#pragma once
#include "ProvinceCrag.h"
#include <algorithm>
#include <vector>

namespace Terra::Province::Crag
{
// Temporary worker data. Sorted only for rejection queries, never for
// emission or random draws. Original radii and closed edge tests win.
class GrassRows
{
    struct Disc {double X,Y,R;};
    std::vector<Disc> Rows;
    double Largest=0.;
    bool Sorted=false;
public:
    explicit GrassRows(std::size_t total){Rows.reserve(total);}
    bool Add(double x,double y,double r)
    {
        if (!(std::abs(x)<=2048. && std::abs(y)<=2048. && r>0. && r<8.)) return false;
        Sorted=false;
        Rows.push_back({x,y,r});
        Largest=std::max(Largest,r);
        return true;
    }
    void Seal()
    {
        std::sort(Rows.begin(),Rows.end(),[](Disc a,Disc b){return a.Y<b.Y;});
        Sorted=true;
    }
    bool Clear(const Block& b) const
    {
        // A hit implies |local| <= box circumradius + disc radius.
        // The axes of a proposed block should be unit length. Leave
        // 1 mm slack for rounding and fall back on unusual transforms.
        const double norm=b.AxisX*b.AxisX+b.AxisY*b.AxisY;
        const double band=Radius(b)+Largest+.001;
        if (!Sorted || !(std::abs(norm-1.)<1.e-8 && band<32. && std::abs(b.Centre.Y)<=2048.))
        {
            for(const auto& p:Rows) if(Touches(b,p.X,p.Y,p.R)) return false;
            return true;
        }
        const auto first=std::lower_bound(Rows.begin(),Rows.end(),b.Centre.Y-band,
            [](Disc a,double y){return a.Y<y;});
        for(auto i=first;i!=Rows.end() && i->Y<=b.Centre.Y+band;++i)
            if (std::abs(i->X-b.Centre.X)<=band && Touches(b,i->X,i->Y,i->R)) return false;
        return true;
    }
};
}
