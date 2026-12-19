// Source-only replay of signed geography and the proposed movement planners.
// StockFixture approximates support with stone bounds and carved terrain.
// Only the native survey can admit an actual tree, sweep a body or test sight.
#include "../../Source/UnwrittenLands/Wildlife/WildCove.h"
#include "../../Source/UnwrittenLands/Wildlife/WildAwareness.h"
#include "../../Source/UnwrittenLands/Wildlife/WildHerd.h"
#include "../../Source/UnwrittenLands/Wildlife/WildBark.h"
#include "../../Source/UnwrittenLands/Verdant/Terra/BoulderSupport.h"
#include "../../Source/UnwrittenLands/Verdant/Wildwood.h"
#include "../Verdant/Biosphere/StockFixture.h"
#include <cstdio>
#ifdef NDEBUG
#error Enable assertions for the wildlife replay
#endif

namespace V=Terra::Valley;
namespace H=Wilds::Herd;
using XY=H::Vector;
using namespace Wilds;

// Reuse Wildwood's physical roots. No sampling from visual-only crowns.
static void Carriers(StockFixture& stand,const V::World& world)
{
    namespace A=Verdant::Arbor::Stand;
    stand.Trees.clear();
    const auto clear=[&](double x,double y,double radius)
    {
        if (stand.OnStone(x,y,radius)) return false;
        for (int k=0;k<stand.River.Count;++k)
        {
            const auto& p=stand.River.Path[k];
            if (std::hypot(x-p.X,y-p.Y)<13.+radius) return false;
        }
        return true;
    };
    for (int j=-30;j<=30;++j)
    for (int i=-30;i<=30;++i)
    {
        auto p=Verdant::Wildwood::Grow(world,i,j,.64f,clear);
        if (!p || A::Find(p->Form)->Intent!=A::Collision::ExistingProxy) continue;
        stand.Trees.push_back({i,j,p->X,p->Y,p->Z,0.,p->Scale,p->Scale,p->Scale});
    }
}

static void Replay(unsigned seed)
{
    const Coast::Field field{seed,512.,84.};
    const bool wild=seed==204;
    const auto world=wild?V::Drumlins::Generate(field):
        seed==205 || seed==207 || seed==222?V::Uplands::Generate(field):V::GenerateCove(field);
    assert(Cove::Reference(&world,1) && !Cove::Reference(&world,2));
    StockFixture stand(world,[](const auto& s,const auto& z){return V::BoulderSupported(8,s,z);},true);
    if (wild) Carriers(stand,world);
    const auto conditions=[&](XY p)
    {
        double root;
        const auto site=world.At(p.X,p.Y);
        assert(site);
        const double z=stand.Ground(p.X,p.Y);
        return Cove::Read(world,p.X,p.Y,{z,std::tan(site->SlopeRad),stand.Cover(p.X,p.Y,root),
                          2.35,z>2. && !stand.Floodplain(p.X,p.Y,z)});
    };
    const auto treeDistance=[&](XY p,double min)
    {
        double nearest=1.e6;
        for (const auto& t:stand.Trees)
        {
            const auto d=H::Delta(p,{t.X,t.Y}).Size2();
            if (d>min*min) nearest=std::min(nearest,d);
        }
        return std::sqrt(nearest);
    };
    std::vector<XY> bark;
    for (const auto& t:stand.Trees)
    {
        const XY p{t.X,t.Y};
        if (p.Size2()>80.*80. || std::min({t.SX,t.SY,t.SZ})<.8 ||
            std::max({t.SX,t.SY,t.SZ})>1.85 || stand.OnStone(t.X,t.Y,.39) ||
            std::abs(t.Z-stand.Ground(t.X,t.Y))>.12) continue;
        const double next=treeDistance(p,.01);
        if (next<1.5 || next>7.6) continue;
        const auto c=conditions(p);
        if (!c || Fitness(Squirrel,*c)<.09) continue;
        const auto id=Site(seed,8,Squirrel,int(std::lround(t.X*10.)),int(std::lround(t.Y*10.)));
        const double front=std::atan2(-t.Y,-t.X);
        for (int i=0;i<14;++i)
        {
            const Bark::Hold grip{front+.39*(i%2?1.:-1.)*((i+1)/2),60.+37.*PathUnit(id,i,285u)};
            if (!Bark::Clear(grip) || Bark::Choose(id,1,grip,grip,true,false,front+H::Circle*.5).Distance<12.) continue;
            bark.push_back(p);
            break;
        }
    }
    std::sort(bark.begin(),bark.end(),[](XY a,XY b){return a.Size2()<b.Size2();});
    int openings=0,exits=0,checked=0;
    XY first{};
    for (int i=0;i<76 && checked<12;++i)
    {
        const auto glade=H::Glade(seed,i);
        const auto p=glade.Location;
        const auto c=conditions(p);
        if (!c || Fitness(Deer,*c)<.075 || stand.Ground(p.X,p.Y)<3.2 || treeDistance(p,0.)>14.) continue;
        ++checked;
        const auto family=H::AtGlade(p,glade.Heading);
        const auto clear=[&](int index,XY end)
        {
            const auto start=family[index],step=H::Delta(end,start);
            const auto axis=step.Size2()<.0001?H::Direction(glade.Heading):step.Unit();
            const XY side{-axis.Y,axis.X};
            const int n=1+int(std::ceil(H::SizeOf(step)/.47));
            for (int j=0;j<=n;++j)
            {
                const auto q=H::Add(start,step.Scale(double(j)/n));
                const double z=stand.Ground(q.X,q.Y);
                if (z<2. || stand.Floodplain(q.X,q.Y,z)) return false;
                for (const auto offset:{axis.Scale(.94),axis.Scale(-.66),side.Scale(.32),side.Scale(-.32)})
                {
                    const XY b=H::Add(q,offset);
                    if (std::abs(stand.Ground(b.X,b.Y)-z)>.28*H::SizeOf(offset) ||
                        treeDistance(b,0.)<.61 || stand.OnStone(b.X,b.Y,.36)) return false;
                }
            }
            return true;
        };
        if (!clear(0,family[0]) || !clear(1,family[1]) || !clear(2,family[2])) continue;
        ++openings;
        const auto key=Site(seed,8,Deer,int(std::lround(10.*p.X)),int(std::lround(10.*p.Y)));
        const std::array<XY,1> approach{{H::Add(p,p.Unit().Scale(-12.))}};
        if (H::Choose(key,1,family,p,p,approach,true,clear).Seconds>0.)
        {
            if (exits==0) first=p;
            ++exits;
        }
    }
    const auto tree=bark.empty()?XY{}:bark.front();
    std::printf("%u/%08x candidates trunks=%zu near=(%.1f,%.1f) glades=%d escapes=%d first=(%.1f,%.1f)\n",
                seed,world.Digest,bark.size(),tree.X,tree.Y,openings,exits,first.X,first.Y);
    std::fflush(stdout);
    assert(!bark.empty() && exits>0);
}

int main()
{
    for (int i=0;i<96;++i)
    {
        const double a=H::Circle*i/96.;
        const auto grip=Bark::Surface(a,85.,true);
        assert(std::abs(std::hypot(grip.X-4.,grip.Y+2.)-16.)<1.e-6);
        const auto leg=Bark::Measure({a,85.},{a,115.},.9,.9,.9,true);
        assert(std::abs(leg.Travel-27.)<1.e-6 && std::abs(leg.Heading)<1.e-6);
    }
    for (auto species:{Squirrel,Deer})
    {
        const double d=Catalogue[species].AlertRadius*.8;
        assert(Notice(species,{d*d,-1.,2.},false)!=Cue::None);
        assert(Notice(species,{d*d,-1.,0.,15.},true)==Cue::None);
        assert(Notice(species,{1.,-1.,0.,15.},true)==Cue::Sight);
        assert(Notice(species,{1.,-1.,5.},false)==Cue::Footfall);
        assert(Activity(species,2.,0.,0.,.3)>Activity(species,2.,1.,13.,.3));
    }
    for (unsigned seed:{31u,205u,204u,1166u,109u,207u,222u}) Replay(seed);
    std::puts("PASS forest opportunities, approach, pause, renewed threat, weather");
}
