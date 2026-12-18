// Preflight actual terrain and fitted channel recipes with no Unreal or mesh
// dependency. Not evidence for final collision, boulders or Confluence velocity.
#include "../../Source/UnwrittenLands/CoastRill.h"
#include "../../Source/UnwrittenLands/Wildlife/WildEcology.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <set>

struct Report
{
    std::set<uint32_t> Pools;
    int Suitable=0,Rejected=0;
    bool operator==(const Report&) const = default;
};

static Report Trial(Coast::Field field)
{
    constexpr int recipe=7;
    std::map<int,double> cache;
    const double step=field.Radius/128.;
    const auto sample=[&](int index)
    {
        assert(index>=0 && index<257*257);
        auto existing=cache.find(index);
        if (existing!=cache.end()) return existing->second;
        return cache[index]=100.*Coast::TerrainHeight(field,recipe,
            (index%257-128)*step,(index/257-128)*step);
    };
    Coast::Rill channel;
    channel.Build(field,Coast::TraceCreek(field,recipe,true,sample),sample,true,true,true);
    Report report;
    for (int i=1;i<channel.Count;++i)
    {
        const auto& a=channel.Path[i-1];
        const auto& b=channel.Path[i];
        const double dx=b.X-a.X,dy=b.Y-a.Y,m=std::hypot(dx,dy);
        if (m<.001) continue;
        const auto point=[&](double along,double lateral)
        {
            const double x=(a.X+b.X)*.5+(along*dx-lateral*dy)/m;
            const double y=(a.Y+b.Y)*.5+(along*dy+lateral*dx)/m;
            const auto q=Coast::RillFace(x/step,y/step);
            const int k=(q.Y+128)*257+q.X+128;
            const double floor=q.At(sample(k),sample(k+q.Step),sample(k+257*q.Step))*.01;
            return channel.Vertex(field,x,y,floor);
        };
        for (double side:{0.,-.26,.26,-.53,.53})
        {
            const auto v=point(0.,side);
            if (v.Bed<1.25 || v.Depth<.145) { ++report.Rejected; continue; }
            Wilds::SiteConditions c{};
            c.Depth=v.Depth;
            c.Current=std::hypot(v.VX,v.VY);
            bool good=Wilds::Fitness(Wilds::Trout,c)>=.075;
            for (double along:{-.59,0.,.59})
                for (double across:{-.32,0.,.32})
                    good &= point(along,side+across).Depth>=.115;
            if (!good) {++report.Rejected; continue;}
            ++report.Suitable;
            const auto id=Wilds::Site(field.Seed,recipe,Wilds::Trout,
                int(std::round(10.*((a.X+b.X)*.5-side*dy/m))),
                int(std::round(10.*((a.Y+b.Y)*.5+side*dx/m))));
            report.Pools.insert(id);
            break;
        }
    }
    return report;
}

int main()
{
    int open=0, closed=0, sites=0;
    for (unsigned seed:{1166u,37u,83u,211u,41u,51u,93u,112u})
    {
        const Coast::Field field{seed,512.,84.};
        const auto a=Trial(field);
        assert(a==Trial(field));
        if (seed==1166u) assert(a.Suitable>0);
        if (a.Suitable) ++open;
        else ++closed;
        sites+=a.Suitable;
    }
    assert(open>0);
    std::printf("PASS repeated 8 v7 channel fits, %d suitable, %d empty, %d candidate reaches before spacing\n",
        open,closed,sites);
}
