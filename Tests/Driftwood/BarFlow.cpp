// Isolated arithmetic cases. No Terra build, synthetic rates and wet pins.
#include "../../Source/UnwrittenLands/Driftwood/BarMargins.h"
#include <cassert>
#include <limits>
#include <optional>

namespace B=Driftwood::Bar;
struct Mock
{
    struct Interval {int Split,Rejoin,Hand;};
    struct Knot {double StageM=0.;};
    std::array<Knot,24> Main{};
    std::array<Knot,9> Side{};
    int Hand=1;
    bool Valid() const {return true;}
    std::uint64_t ChartSignature() const {return 91;}
    std::uint64_t Digest() const {return 44;}
    int Junction(int) const {return 6;}
    int Mouth() const {return 22;}
    std::optional<Interval> Bar() const {return Interval{10,18,Hand};}
    std::span<const Knot> Course(int r) const {if (r==0) return Main;return Side;}
};

int main()
{
    Mock g;
    const B::Frame now{8,7,91,44,9,10.};
    std::array<B::Row,9> rows{};
    for (int hand:{-1,1}) for (int sign:{-1,0,1})
    {
        g.Hand=hand;
        for (int j=0;j<9;++j)
        {
            const auto v=std::uint64_t(100+j);
            const auto p=j?rows[j-1].Main.Vertex:0;
            const auto q=j?rows[j-1].Side.Vertex:0;
            const double offset=hand*std::max(0,3-std::abs(j-4))*2.;
            const double flow=j==4 ? -.25:.7;
            B::Tap a{v,p,j*3.,0.,11.-j*.05,.81,.9,0.};
            B::Tap b=a;
            b.Prior=q;
            if (offset)
            {
                b.Vertex+=100;
                b.Y=offset;
                b.U=flow;
            }
            const double side=2.*sign;
            rows[j]={now,10+j,j,a,b,8.,8.-side,side};
        }
        int common=0,main=0,side=0;
        double mainEnd=0.,sideEnd=0.;
        bool reverse=false;
        auto check=[&](const B::Link& e)
        {
            assert(e.EndM>e.StartM);
            if (e.Reach!=3) {assert(mainEnd==e.StartM);mainEnd=e.EndM;}
            if (e.Reach!=0)
            {
                assert(sideEnd==e.BranchStartM && e.BranchEndM>sideEnd);
                sideEnd=e.BranchEndM;
            }
            if (e.Reach==-1) {++common; assert(e.RateA==8.);}
            else if (!e.Reach) {++main;assert(e.RateA==8.-2.*sign);}
            else {++side;reverse|=e.AlongB<0.;assert(e.RateA==2.*sign);}
        };
        assert(B::visit(g,now,rows,check) && common==2 && main==6 && side==6 && reverse);
        assert(sideEnd>mainEnd+3.);
        std::array<B::Cut,9> cuts{};
        for (int j=0;j<9;++j)
        {
            const auto& r=rows[j];
            cuts[j]={now,r.Main.Vertex,r.Side.Vertex,r.shared()?B::Shape::Shared:B::Shape::AllWet};
        }
        cuts[4].Type=B::Shape::DryBar;
        cuts[4].FromMainM=1.5;cuts[4].FromSideM=2.;
        int rendered=0;
        auto submit=[&](const B::Row& r,const B::Span& strip)
        {
            ++rendered;
            if (r.SideIndex==4)
            {
                for (int i=150;i<=400;++i)
                {
                    const auto c=strip.at(.01*i,true);
                    assert(c.Trunk==0. && c.Branch==0. && c.Common==0.);
                }
                assert(strip.at(1.,true).Trunk==1. && strip.at(5.,true).Branch==1.);
                assert(strip.at(1.,false).Trunk==0.);
            }
            if (r.shared()) assert(strip.at(0.,true).Common==1.);
            if (r.SideIndex==7)
                assert(std::abs(B::receiver(r,.8,.2,.1)-(sign==1?.65:.8))<1.e-9);
        };
        assert(B::margins(g,now,rows,cuts,submit) && rendered==9);
        auto slack=rows[7];
        slack.Trunk=8.;slack.Branch=-8.;
        for (double net:{-1.e-10,0.,1.e-10})
        {
            slack.Combined=net;
            assert(B::receiver(slack,.8,.2,.1)==.1);
        }
        cuts[4].FromSideM=4.5;
        assert(!B::margins(g,now,rows,cuts,submit) && rendered==9);
        cuts[4].FromSideM=2.;
        cuts[7].Stamp.Water++;
        assert(!B::margins(g,now,rows,cuts,submit) && rendered==9);
        for (int fault=0;fault<13;++fault)
        {
            auto bad=rows;
            auto& r=bad[4];
            switch (fault)
            {
            case 0:r.Stamp.WorldHigh++;break;
            case 1:r.Side.DepthM=0.;break;
            case 2:r.Main.Prior=0;break;
            case 3:r.Branch+=1.;break;
            case 4:r.Stamp.Seconds+=.01;break;
            case 5:r.Side.U=std::numeric_limits<double>::quiet_NaN();break;
            case 6:bad.back().Side.X+=.01;break;
            case 7:r.Side.Y*=-1.;break;
            case 8:r.SideIndex++;break;
            case 9:r.Stamp.Terrain++;break;
            case 10:r.Side.Vertex=r.Main.Vertex;bad[5].Side.Prior=r.Main.Vertex;break;
            case 11:r.Side.Vertex=bad[3].Main.Vertex;bad[5].Side.Prior=r.Side.Vertex;break;
            // The side is left of each paired point but cuts across the
            // main bend between rows 3 and 4 at unequal progress.
            case 12:r.Main.Y=5.9*hand;r.Side.X=14.9;break;
            }
            int count=0;
            assert(!B::visit(g,now,bad,[&](const auto&){++count;}) && !count);
        }
    }
}
