#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <queue>
#include <span>
#include <vector>

// Offline survey of the original centimetre mesh. The shoreline and creek
// may subsequently cut through any lip. Never use this to answer WaterAt.
// Work in whole centimetres to keep ties independent of traversal order.
namespace Mosaic::Basins
{
struct Hollow
{
    int Low,FloorCm,SpillCm,Interior;
    // Projected triangles with all three vertices submerged at the sill.
    // Omitting the partial shore triangles gives a conservative lower bound.
    double AreaM2=0.,VolumeM3=0.;
    double WettedM2=0.,CapacityM3=0.;
};

// Projected area and integrated positive depth at the sill on a triangular
// facet. Depth at each corner is signed centimetres. A single wet corner
// forms a similar subtriangle. A single dry one removes a dry subtriangle.
inline std::pair<double,double> Clip(double area,double a,double b,double c)
{
    if (a<b) std::swap(a,b);
    if (b<c) std::swap(b,c);
    if (a<b) std::swap(a,b);
    if (a<=0.) return {};
    if (b<=0.)
    {
        const double patch=area*(a/(a-b))*(a/(a-c));
        return {patch,patch*a/300.};
    }
    const double dry=c<0. ? area*(c/(c-a))*(c/(c-b)) : 0.;
    return {area-dry,(area*(a+b+c)-dry*c)/300.};
}

struct Result
{
    bool Valid=false;
    std::vector<Hollow> Hollows;
};

inline Result Survey(std::span<const int> floor,int side,double pitch)
{
    if (side<3 || side>257 || int(floor.size())!=side*side ||
        !(pitch>=.25 && pitch<=8.)) return {};
    constexpr int Unseen=1000001;
    const int count=side*side;
    std::vector<int> spill(count,Unseen);
    using Front=std::pair<int,int>;
    std::priority_queue<Front,std::vector<Front>,std::greater<Front>> front;
    for (int i=0;i<count;++i)
    {
        if (floor[i]<=-Unseen || floor[i]>=Unseen) return {};
        if (i%side==0 || i%side==side-1 || i<side || i>=count-side)
        {
            spill[i]=floor[i];
            front.emplace(floor[i],i);
        }
    }

    // Only the NW-SE cut between mesh vertices (x+1,y) and (x,y+1)
    // crosses a grid cell. A square four- or eight-neighbour fill would
    // respectively invent or destroy some real drainage paths.
    auto neighbours=[side](int i,const auto& visit)
    {
        const int x=i%side,y=i/side;
        if (x) visit(i-1);
        if (y) visit(i-side);
        if (x+1<side) visit(i+1);
        if (y+1<side) visit(i+side);
        if (x && y+1<side) visit(i+side-1);
        if (y && x+1<side) visit(i-side+1);
    };
    while (!front.empty())
    {
        const auto [level,from]=front.top();
        front.pop();
        neighbours(from,[&](int j)
        {
            // Popping the minimum reachable boundary guarantees that no
            // later approach can lower this vertex's escape elevation.
            if (spill[j]!=Unseen) return;
            spill[j]=std::max(level,floor[j]);
            front.emplace(spill[j],j);
        });
    }

    Result result{true,{}};
    std::vector<int> owner(count,-1),members;
    for (int i=0;i<count;++i)
    {
        if (spill[i]<=floor[i] || owner[i]!=-1) continue;
        const int id=int(result.Hollows.size());
        owner[i]=id;
        members.clear();
        members.push_back(i);
        int low=i;
        for (size_t j=0;j<members.size();++j)
        {
            const int k=members[j];
            if (floor[k]<floor[low] || (floor[k]==floor[low] && k<low)) low=k;
            neighbours(k,[&](int next)
            {
                if (owner[next]!=-1 || floor[next]>=spill[i] || spill[next]!=spill[i]) return;
                owner[next]=id;
                members.push_back(next);
            });
        }
        result.Hollows.push_back({low,floor[low],spill[i],int(members.size())});
    }
    const double area=.5*pitch*pitch;
    auto add=[&](int a,int b,int c)
    {
        const int id=std::max({owner[a],owner[b],owner[c]});
        if (id<0) return;
        // Adjacent wet vertices share an escape height and component.
        auto& h=result.Hollows[id];
        const auto [wet,capacity]=Clip(area,h.SpillCm-floor[a],h.SpillCm-floor[b],h.SpillCm-floor[c]);
        h.WettedM2+=wet;
        h.CapacityM3+=capacity;
        if (owner[a]==id && owner[b]==id && owner[c]==id)
        {
            h.AreaM2+=area;
            h.VolumeM3+=capacity;
        }
    };
    for (int y=0;y<side-1;++y)
    for (int x=0;x<side-1;++x)
    {
        const int i=x+side*y;
        add(i,i+1,i+side);
        add(i+1,i+side,i+side+1);
    }
    return result;
}
}
