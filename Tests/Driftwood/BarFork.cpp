// Separate C++20 trial for an admitted Terra BAR2 proof. Reuse its already
// built ground. No engine, generator or material invocation in this test.
#include "../../Source/UnwrittenLands/Driftwood/BarFork.h"
#include "../../Source/UnwrittenLands/Driftwood/BarMargins.h"
#include <limits>

namespace Driftwood::Bar::Proof
{
bool checkFork(const Terra::Province::Ground& g)
{
    namespace F=Confluence::Fork;
    if (!g.Valid()) return false;
    const auto bar=g.Bar();
    const auto main=g.Course(0),side=g.Course(3);
    if (!bar || side.size()<4 || side.size()>128) return false;
    const Frame now{8,7,g.ChartSignature(),g.Digest(),9,10.};
    std::vector<WetPair> wet;
    // Synthetic accepted geometry and current for a directional control.
    // The centre of the side arm runs upstream even with positive Q.
    for (int j=0;j<int(side.size());++j)
    {
        const int i=bar->Split+j;
        const auto& a=main[i];
        const auto& b=side[j];
        const bool shared=!j || j==int(side.size())-1;
        const double u=j==int(side.size()/2) ? -.25:.7;
        const std::uint64_t id=100u+std::uint64_t(j);
        Tap m{id,j ? wet.back().Main.Vertex:0,a.X,a.Y,6.,.8,.9,.1};
        Tap s{shared ? id:id+200,j ? wet.back().Side.Vertex:0,b.X,b.Y,6.,.8,shared ? .9:u,.1};
        wet.push_back({now,i,j,m,s});
    }
    for (double share:{0.,.35,1.})
    {
        const F::Input expected{now.Layout,now.Terrain,3,share};
        const auto q=F::Route(g,expected,[](int r,int i,std::uint32_t area)
        {
            return .000012*area+(r!=3 && !i ? .35:0.);
        });
        if (!q) return false;
        bool valid=false;
        int calls=0;
        const auto read=[&](ForkView view)
        {
            ++calls;
            const auto last=view.Pairs.back();
            const auto j=wet.size()/2;
            valid=view.Budget.Revision==3 && view.Budget.SideShare==share &&
                view.Pairs.size()==wet.size() && view.Pairs[j].Side.U==-.25 &&
                view.Pairs[j].Branch==q->Rows[j].SideM3s &&
                last.shared() && last.Main.Prior!=last.Side.Prior &&
                last.Combined==q->Combined.Line[0][bar->Rejoin].OutM3s &&
                std::abs(receiver(last,0.,1.,.5)-last.Branch/last.Combined)<1.e-10;
        };
        if (!inspectFork(g,now,expected,*q,wet,read) || calls!=1 || !valid) return false;
        for (int fault=0;fault<17;++fault)
        {
            auto samples=wet;
            auto bad=*q;
            auto& r=bad.Rows[1];
            auto& t=bad.Combined.Line[0][r.Land.MainIndex];
            switch (fault)
            {
            case 0:++bad.Source.Revision;break;
            case 1:++bad.Source.Layout;break;
            case 2:++bad.Combined.Terrain;break;
            case 3:bad.Source.SideShare=.42;break;
            case 4:++r.Land.SideIndex;break;
            case 5:++r.Land.MainM2;break;
            case 6:t.BranchM3s=1.;break;
            case 7:++t.OutM3s;break;
            case 8:r.MainM3s+=.01;r.SideM3s-=.01;break;
            case 9:r.MainLocalM3s=std::numeric_limits<double>::infinity();break;
            case 10:samples.clear();break;
            case 11:samples.back().Side.Prior=0;break;
            case 12:++samples[2].Stamp.Water;break;
            case 13:samples[2].Side.DepthM=0.;break;
            case 14:++samples[1].MainIndex;break;
            case 15:bad.Combined.Line[0].resize(1);break;
            case 16:bad.Rows.pop_back();break;
            }
            if (inspectFork(g,now,expected,bad,samples,read) || calls!=1) return false;
        }
    }
    return true;
}
}
