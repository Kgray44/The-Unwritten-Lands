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
    int Suitable=0,Rejected=0,Interior=0,Shallow=0;
    double Shallowest=1000.,MinCenter=1000.,MinEnd=1000.;
    int Checks=0,Invalid=0;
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
            // Probe the inside of the footprint as well as the survey grid.
            // Extremes include the 14 cm escape and the longest tail reach.
            // This is a stress test, not a replacement for the final triangles.
            for (int x=-7;x<=7;++x)
            for (int y=-4;y<=4;++y)
            {
                const auto body=point(.08*x,side+.08*y);
                assert(std::isfinite(body.Bed) && std::isfinite(body.Depth));
                report.Shallowest=std::min(report.Shallowest,body.Depth);
                ++report.Interior;
                if (body.Depth<=.108) ++report.Shallow;
            }
            const auto id=Wilds::Site(field.Seed,recipe,Wilds::Trout,
                int(std::round(10.*((a.X+b.X)*.5-side*dy/m))),
                int(std::round(10.*((a.Y+b.Y)*.5+side*dx/m))));
            report.Pools.insert(id);
            const double escape=point(.59,side).Depth>point(-.59,side).Depth?.14:-.14;
            for (int j=0;j<3;++j)
            for (int frame=0;frame<48;++frame)
            {
                constexpr double tau=6.283185307179586;
                const double phase=Wilds::Unit(Wilds::Member(id,j))*tau;
                const double t=frame*.37;
                const double alarm=(frame%5)*.25;
                const double x=(j-1)*.19+.08*std::sin(1.9*t+phase)+alarm*escape;
                const double y=side+(j-1)*.17+.03*std::cos(1.57*t+phase);
                const auto center=point(x,y);
                double yaw=0.;
                if (std::hypot(center.VX,center.VY)>.05)
                    yaw=std::atan2(center.VY,center.VX)-std::atan2(dy,dx);
                yaw+=(8.*std::sin(t*2.+phase)+12.*alarm)*tau/360.;
                const double co=std::cos(yaw),si=std::sin(yaw);
                const auto nose=point(x-.12*co,y-.12*si);
                const auto tail=point(x+.16*co,y+.16*si);
                report.MinCenter=std::min(report.MinCenter,center.Depth);
                report.MinEnd=std::min({report.MinEnd,nose.Depth,tail.Depth});
                ++report.Checks;
                if (center.Depth<=.108 || std::min(nose.Depth,tail.Depth)<=.098)
                    ++report.Invalid;
            }
            break;
        }
    }
    return report;
}

int main()
{
    int open=0, closed=0, sites=0, probes=0,shallow=0;
    double minimum=1000.,center=1000.,tip=1000.;
    int checks=0,invalid=0;
    for (unsigned seed:{1166u,37u,83u,211u,41u,51u,93u,112u})
    {
        const Coast::Field field{seed,512.,84.};
        const auto a=Trial(field);
        assert(a==Trial(field));
        if (seed==1166u) assert(a.Suitable>0);
        if (a.Suitable) ++open;
        else ++closed;
        sites+=a.Suitable;
        minimum=std::min(minimum,a.Shallowest);
        center=std::min(center,a.MinCenter);
        tip=std::min(tip,a.MinEnd);
        checks+=a.Checks;
        invalid+=a.Invalid;
        probes+=a.Interior;
        shallow+=a.Shallow;
    }
    std::printf("Footprint probes %d interior shallow %d min depth %.4f m\n",probes,shallow,minimum);
    std::printf("Path samples %d, invalid %d, min center column %.4f m, min endpoint column %.4f m\n",
        checks,invalid,center,tip);
    if (invalid) return 1;
    assert(open>0 && probes==135*sites && checks==144*sites);
    std::printf("PASS repeated 8 v7 channel fits, %d suitable, %d empty, %d candidate reaches before spacing\n",
        open,closed,sites);
}
