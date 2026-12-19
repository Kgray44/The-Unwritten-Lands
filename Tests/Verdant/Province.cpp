#include "../../Source/UnwrittenLands/Verdant/ProvinceTile.h"
#include "../../Source/UnwrittenLands/Verdant/Biosphere/ForestSurface.h"
#include "../../Source/UnwrittenLands/Verdant/Biosphere/ForestAccess.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <numeric>

namespace P=Verdant::Province;
struct Fixture
{
    P::Chart Map;
    bool Missing=false;
    bool Valid() const {return true;}
    unsigned Seed() const {return Map.Seed;}
    std::uint64_t ChartSignature() const {return Map.Signature();}
    std::uint64_t Digest() const {return 17;}
    std::optional<Terra::Province::Site> At(int x,int y) const
    {
        if(Missing && x==23 && y==3) return {};
        Terra::Province::Site s{};
        s.X=x;s.Y=y;s.ElevationM=13.+.01*x+.15*std::sin(.3*y);
        s.CoastM=Map.Coast(x,y);s.BankM=y-3.;s.ChannelM=std::abs(double(y));
        s.SmoothZ=1.;s.Solar=s.Moisture=s.Soil=.5;s.Bedrock=.19;s.Hardness=.7;
        return s;
    }
};
static void Match(const P::Vertex& a,const P::Vertex& b)
{
    assert(a.HeightCm==b.HeightCm && a.East==b.East && a.North==b.North && a.Up==b.Up);
    assert(a.Material.Woods==b.Material.Woods && a.Material.Meadow==b.Material.Meadow);
    const auto& p=a.Material.Site; const auto& q=b.Material.Site;
    assert(p.Hardness==q.Hardness && p.Moisture==q.Moisture && p.Bedrock==q.Bedrock && p.Deposit==q.Deposit);
}
int main()
{
    std::set<std::uint64_t> layouts;
    std::set<int> spacings;
    double minStart=1024.,minWater=1024.;
    for(unsigned seed=0;seed<256;++seed)
    {
        const auto m=P::Make(seed);
        assert(m.Signature()==P::Make(seed).Signature() && layouts.insert(m.Signature()).second);
        assert(m.Left.back()==m.Main[3] && m.Right.back()==m.Main[5]);
        assert(std::abs(m.Coast(m.Main[7].X,m.Main[7].Y))<.1 && m.Coast(m.Main[8].X,m.Main[8].Y)<0.);
        minStart=std::min(minStart,m.Coast(m.Start.X,m.Start.Y));
        const auto check=[&](const auto& river)
        {
            for(std::size_t i=1;i<river.size();++i)
            {
                const auto p=river[i-1],q=river[i];
                const double dx=q.X-p.X,dy=q.Y-p.Y,x=m.Start.X-p.X,y=m.Start.Y-p.Y;
                const double t=std::clamp((x*dx+y*dy)/(dx*dx+dy*dy),0.,1.);
                minWater=std::min(minWater,std::hypot(x-t*dx,y-t*dy));
            }
        };
        check(m.Main);check(m.Left);check(m.Right);
        unsigned roster=0;
        for(const auto& a:m.Districts)
        {
            assert(a.Family<16 && a.RadiusM>0.);
            roster|=1u<<a.Family;
            const auto mix=m.Affinity(a.Centre.X,a.Centre.Y);
            assert(std::abs(1.-std::accumulate(mix.begin(),mix.end(),0.))<1.e-9);
        }
        assert(roster==65535);
        const auto a=m.Districts[0].Centre,b=m.Districts[1].Centre;
        spacings.insert(int(std::hypot(a.X-b.X,a.Y-b.Y)));
    }
    assert(spacings.size()>100 && minStart>140. && minWater>65.);
    const auto& ix=P::Topology();
    assert(ix.size()==24576);
    for(int i=0;i<4096;++i)
    {
        const int a=i+i/64;
        const int tri[]{a,a+65,a+1,a+66,a+1,a+65};
        for(int k=0;k<6;++k) assert(ix[i*6+k]==tri[k]);
    }
    Fixture land{P::Make(204)};
    const auto now=[](){return true;};
    const auto a=P::MakeTile(land.Map,land,0,0,now),b=P::MakeTile(land.Map,land,-1,0,now),
               c=P::MakeTile(land.Map,land,0,-1,now);
    assert(a && b && c && a->Nodes.size()==4225);
    for(int i=0;i<=64;++i){Match(a->At(0,i),b->At(64,i));Match(a->At(i,0),c->At(i,64));}
    assert(!P::MakeTile(land.Map,land,16,0,now));
    assert(!P::MakeTile(P::Make(203),land,0,0,now));
    int count=0;
    assert(!P::MakeTile(land.Map,land,0,0,[&]{return ++count<31;}));
    land.Missing=true;
    assert(!P::MakeTile(land.Map,land,0,0,now));
    std::printf("256 layouts, 16 anchors each, %zu distances, min start coast %.2f guide %.2f m, 130 seam checks, %zu faces\n",
        spacings.size(),minStart,minWater,ix.size()/3);
}
