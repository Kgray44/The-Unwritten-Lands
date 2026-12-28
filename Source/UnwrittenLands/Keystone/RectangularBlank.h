#pragma once
#include "Measurements.h"
#include <algorithm>
#include <array>
#include <map>
#include <set>
#include <vector>

namespace Keystone::RectangularBlank
{
// Restricted rectangular stock geometry in the game, in micrometres.
// This checks a supplied mesh against a supplied numerical observation;
// it does not establish physical provenance or permit any operation.
using Point=std::array<std::int32_t,3>;
struct Surface
{
    std::vector<Point> VertexUm;
    std::vector<std::uint32_t> Triangles;
};
struct Shape
{
    Microns Length{},Width{},Depth{},Error{};
    bool Bend{};
};
// Require closed, consistently wound triangles and complete face coverage.
// Double areas remain exact without a large signed triple product.
inline bool ClosedBlank(const Surface& surface,const Shape& size,std::uint64_t measuredMm3)
{
    const auto& v=surface.VertexUm;
    const auto& f=surface.Triangles;
    if (v.size()<8 || v.size()>4096 || f.size()<36 || f.size()>24576 || f.size()%3 ||
        !measuredMm3 || size.Bend || size.Error<1 || size.Error>1000) return false;
    const std::array<Microns,3> dims{size.Length,size.Width,size.Depth};
    Point lo=v.front(),hi=lo;
    for (const auto& p:v)
        for (int j=0;j<3;++j)
        {
            if (p[j]<-10'000'000 || p[j]>10'000'000) return false;
            lo[j]=std::min(lo[j],p[j]);
            hi[j]=std::max(hi[j],p[j]);
        }
    for (int j=0;j<3;++j)
        if (dims[j]<=0 || dims[j]>(j ? 1000000 : 5000000) || dims[j]%1000 ||
            dims[j]!=hi[j]-lo[j]) return false;
    std::array<Microns,6> remaining{};
    for (int j=0;j<3;++j)
        remaining[2*j]=remaining[2*j+1]=2*dims[(j+1)%3]*dims[(j+2)%3];
    std::map<Point,std::set<Point>> links;
    std::vector<bool> used(v.size());
    for (std::size_t i=0;i<f.size();i+=3)
    {
        for (const auto n:{f[i],f[i+1],f[i+2]})
        {
            if (n>=v.size()) return false;
            used[n]=true;
        }
        const auto& a=v[f[i]];
        const auto& b=v[f[i+1]];
        const auto& c=v[f[i+2]];
        if (!links[a].insert(b).second || !links[b].insert(c).second ||
            !links[c].insert(a).second) return false;
        int j=0;
        while (j<3 && (a[j]!=b[j] || a[j]!=c[j] || (a[j]!=lo[j] && a[j]!=hi[j]))) ++j;
        if (j==3) return false;
        const int u=(j+1)%3,w=(j+2)%3;
        const auto area=Microns(b[u]-a[u])*(c[w]-a[w])-Microns(c[u]-a[u])*(b[w]-a[w]);
        const bool positive=a[j]==hi[j];
        if (!area || (area>0)!=positive) return false;
        auto& left=remaining[2*j+int(positive)];
        if (std::abs(area)>left) return false;
        left-=std::abs(area);
    }
    if (remaining!=decltype(remaining){} || links.size()+f.size()/3!=2+f.size()/2 ||
        std::find(used.begin(),used.end(),false)!=used.end()) return false;
    std::set<Point> visited;
    std::vector<Point> walk{v.front()};
    while (!walk.empty())
    {
        const auto p=walk.back();
        walk.pop_back();
        if (!visited.insert(p).second) continue;
        for (const auto& q:links.at(p))
        {
            if (!links.at(q).contains(p)) return false;
            walk.push_back(q);
        }
    }
    return visited.size()==links.size() &&
        measuredMm3==std::uint64_t(dims[0]/1000)*std::uint64_t(dims[1]/1000)*std::uint64_t(dims[2]/1000);
}
}
