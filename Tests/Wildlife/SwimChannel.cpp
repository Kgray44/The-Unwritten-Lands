// Preflight actual terrain and fitted channel recipes with no Unreal or mesh
// dependency. Not evidence for final collision, boulders or Confluence velocity.
#include "../../Source/UnwrittenLands/CoastDischarge.h"
#include "../../Source/UnwrittenLands/Wildlife/WildTravel.h"
#include "../../Source/UnwrittenLands/Wildlife/TroutDart.h"
#include <cassert>
#ifdef NDEBUG
#error Run with assertions enabled.
#endif

struct FishMove
{
    int Mode=0;
    double X=0.,Y=0.,ToX=0.,ToY=0.,Start=0.,Duration=1.,Turn=0.;
};
#include <cstdio>
#include <map>
#include <set>

struct Report
{
    std::set<uint32_t> Pools;
    int Suitable=0,Rejected=0,Interior=0,Shallow=0;
    double Shallowest=1000.,MinCenter=1000.,MinEnd=1000.;
    int Checks=0,Invalid=0,Escaped=0,Held=0,DartSamples=0,Failed=0;
    double Longest=0.,Shortest=999.;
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
    const auto route=Coast::TraceCreek(field,recipe,true,sample);
    channel.Build(field,route,sample,true,true,true);
    channel.FocusRapids();
    Coast::Catchment basin;
    basin.Gather(route,sample);
    Coast::Discharge budget;
    budget.Build(field,channel,[&](double x,double y)
    {
        const auto q=Coast::RillFace(x/step,y/step);
        const int k=(q.Y+128)*257+q.X+128;
        return q.At(sample(k),sample(k+q.Step),sample(k+257*q.Step))*.01;
    },true,&route,&basin);
    if (budget.End)
    {
        assert(budget.Spring>0. && budget.Spring<budget.Rate && budget.Rate<=.850001);
        for (int j=0;j<budget.End*5;j++) assert(budget.Target(.2*j)<=budget.Target(.2*(j+1)));
    }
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
            auto p=channel.Vertex(field,x,y,floor);
            if (p.Depth>0.) budget.Apply(channel,p,1,channel.Count-1);
            return p;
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
            const auto wet=[&](int x,int y){return point(.01*x,side+.01*y).Depth>=.12;};
            const int up=Wilds::SwimReach(-1,wet),down=Wilds::SwimReach(1,wet);
            report.Longest=std::max(report.Longest,.01*(up+down));
            report.Shortest=std::min(report.Shortest,.01*(up+down));
            // Exercise the production host decision over the fitted v7
            // channel. Every body starts in contact. Check intermediate
            // centers and a turning fish's head/tail envelope as well.
            const auto water=[&](double x,double y,double minimum){ return point(.01*x,side+.01*y).Depth>=minimum; };
            for (int slot=0;slot<3;++slot)
            for (double clock:{4.,17.,31.,43.})
            {
                const auto normal=[&](double t){return Wilds::Swim(id,slot,t,up,down);};
                const auto start=normal(clock);
                std::array<Wilds::Dart::Foot,1> walkers{{{start.Along,start.Across,-12.,0.,99.}}};
                FishMove move;
                const auto change=Wilds::Dart::Guide(move,clock,start,up,down,walkers,false,
                    Wilds::Unit(Wilds::Member(id,slot)),water,normal);
                assert(change.Alarm && change.Updated);
                if (move.Mode==3)
                {
                    ++report.Held;
                    std::printf("Held seed %u slot %d key %u at %.1f,%.1f reach %d/%d\n",
                        field.Seed,slot,id,start.Along,start.Across,up,down);
                    continue;
                }
                assert(move.Mode==1);
                ++report.Escaped;
                double prior=0.;
                for (int stepIndex=0;stepIndex<=24;++stepIndex)
                {
                    const double t=clock+move.Duration*stepIndex/24.;
                    const auto fish=Wilds::Dart::Sample(move,t,normal(t));
                    const double gap=std::hypot(fish.Along-start.Along,fish.Across-start.Across);
                    assert(gap>=prior-.001); prior=gap;
                    const double x=fish.Along*.01,y=side+fish.Across*.01;
                    ++report.DartSamples;
                    bool valid=point(x,y).Depth>.108;
                    for (int turn=0;turn<8;++turn)
                    {
                        const auto angle=.7853981633974483*turn;
                        valid&=point(x+.16*std::cos(angle),y+.16*std::sin(angle)).Depth>.098;
                    }
                    if (!valid) ++report.Failed;
                }
            }
            for (int j=0;j<3;++j)
            for (int frame=0;frame<144;++frame)
            {
                constexpr double tau=6.283185307179586;
                const double phase=Wilds::Unit(Wilds::Member(id,j))*tau;
                const double t=frame*.61;
                const auto fish=Wilds::Swim(id,j,t,up,down);
                const double alarm=(frame%5)*.25;
                const double x=.01*fish.Along;
                const double y=side+.01*fish.Across;
                const auto center=point(x,y);
                double yaw=0.;
                if (std::hypot(center.VX,center.VY)>.05)
                    yaw=std::atan2(center.VY,center.VX)-std::atan2(dy,dx);
                yaw=Wilds::SwimYaw(std::cos(yaw),std::sin(yaw),fish.Travel,j);
                yaw+=(8.*std::sin(t*2.+phase)+12.*alarm)*tau/360.;
                const double co=std::cos(yaw),si=std::sin(yaw);
                const auto nose=point(x+.12*co,y+.12*si);
                const auto tail=point(x-.16*co,y-.16*si);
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
    int checks=0,invalid=0,fled=0,held=0,samples=0,bad=0;
    for (unsigned seed:{1166u,37u,83u,211u,41u,51u,93u,112u})
    {
        const Coast::Field field{seed,512.,84.};
        const auto a=Trial(field);
        assert(a==Trial(field));
        if (seed==1166u) assert(a.Suitable>0);
        if (a.Suitable) std::printf("seed %u, potential reach %.2f..%.2f m, %d invalid\n",seed,a.Shortest,a.Longest,a.Invalid);
        if (a.Suitable) ++open;
        else ++closed;
        fled+=a.Escaped; held+=a.Held; samples+=a.DartSamples; bad+=a.Failed;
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
    std::printf("On-body trials %d escaped %d held %d samples %d unsafe %d\n",fled+held,fled,held,samples,bad);
    if (invalid || bad || !fled || fled+held!=sites*12) return 1;
    assert(open>0 && probes==135*sites && checks==432*sites);
    std::printf("PASS repeated 8 v7 channel fits, %d suitable, %d empty, %d candidate reaches before spacing\n",
        open,closed,sites);
}
