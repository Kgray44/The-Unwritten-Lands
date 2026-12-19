#include "../../Source/UnwrittenLands/Wildlife/WildHerd.h"
#include <cassert>
#include <cstdio>
#include <vector>

int main()
{
    using namespace Wilds::Herd;
    int escapes=0,moves=0,blocked=0;
    double worst=9.;
    for(unsigned int k=1;k<=96;++k)
    {
        const auto angle=k*Circle/96.;
        auto p=AtGlade({36.,3.},angle);
        const auto start=Center(p);
        Vector prior=start;
        std::vector<Vector> people;
        auto dry=[](int,Vector){return true;};
        int count=0;
        for(unsigned int j=0;j<48;++j)
        {
            auto leg=Choose(k,j,p,start,prior,people,false,dry);
            if (leg.Seconds==0.) continue;
            ++count;
            ++moves;
            assert(leg.Probes<=4);
            for(int f=0;f<=64;++f)
            {
                auto group=Locations(p,leg,(leg.Seconds+Lag(2,false))*f/64.,false);
                for (int i=0;i<3;++i) for(int h=0;h<i;++h)
                    worst=std::min(worst,SizeOf(Delta(group[i],group[h])));
            }
            prior=Center(p);
            p=leg.To;
            assert(SizeOf(Delta(Center(p),start))<11.01);
        }
        assert(count>6);
        const auto visitor=Add(Center(p),Direction(angle).Scale(16.));
        people.push_back(visitor);
        people.push_back(Add(Center(p),Direction(angle+.7).Scale(23.)));
        for (unsigned j=0;j<8;++j)
        {
            auto leg=Choose(k,j,p,start,prior,people,true,dry);
            if (leg.Seconds==0.) continue;
            ++escapes;
            for (int i=0;i<3;++i)
            for (auto v:people)
                assert(Delta(leg.To[i],p[i]).Dot(Delta(v,p[i]))<=1.e-7);
            const auto halfway=Locations(p,leg,leg.Seconds*.5,true);
            const auto restart=Locations(halfway,leg,0.,true);
            for(int i=0;i<3;++i) assert(SizeOf(Delta(halfway[i],restart[i]))<1.e-8);
            prior=Center(p);
            p=leg.To;
        }
        const auto clearShort=[&](int index,Vector goal){return SizeOf(Delta(goal,p[index]))<4.8;};
        auto narrow=Choose(k,39,p,start,prior,people,true,clearShort);
        assert(narrow.Seconds>0. && narrow.Probes<=4);
        auto unsafe=Choose(k,40,p,start,prior,people,true,[](int i,Vector){return i!=1;});
        assert(unsafe.Seconds==0. && unsafe.Probes<=4);
        blocked+=unsafe.Probes>0;
    }
    // A walker stepping into the formation must not pin all three
    // animals in the open. Each lateral move still increases separation.
    for (unsigned k=1;k<=96;++k)
    {
        const auto p=AtGlade({0.,0.},k*Circle/96.);
        const std::array<Vector,1> visitor{{Center(p)}};
        const auto plan=Choose(k,1,p,{},Center(p),visitor,true,[](int,Vector){return true;});
        assert(plan.Seconds>0. && plan.Probes<=4 && Together(plan.To));
        for (int i=0;i<Size;++i)
            assert(Delta(plan.To[i],p[i]).Dot(Delta(visitor[0],p[i]))<=1.e-7);
    }
    // WildwoodWalkA stalled at a stand of trees. A clear exit to
    // either side must be reachable on retry before the probe budget runs
    // out, including when the only opening ahead needs a short stride.
    const auto edge=AtGlade({0.,0.},0.);
    const std::array<Vector,1> approach{{Add(edge[2],{-18.,0.})}};
    for (unsigned j=1;j<=96;++j)
    for (int opening:{-1,0,1})
    {
        const auto passage=[&](int i,Vector goal)
        {
            const auto step=Delta(goal,edge[i]);
            if (!opening) return SizeOf(step)<4.8 && std::abs(step.Unit().Y)<.25;
            return step.Unit().Y*opening>.2;
        };
        const auto leg=Choose(277067188u,j,edge,{},Center(edge),approach,true,passage,true);
        assert(leg.Seconds>0. && leg.Probes<=4 && Together(leg.To));
        for (int i=0;i<Size;++i)
        {
            assert(passage(i,leg.To[i]));
            assert(Delta(leg.To[i],edge[i]).Dot(Delta(approach[0],edge[i]))<=1.e-7);
        }
    }
    assert(worst>1.94 && moves>1800 && escapes>380 && blocked>60);
    for(int i=0;i<4;++i)
    for(bool flight:{true,false})
    for(int k=0;k<240;++k)
    {
        auto foot=Hoof(k/240.,flight,i);
        const auto phase=Contact(k/240.,1.,flight,i,{},1.);
        const auto redirect=Contact(0.,0.,!flight,i,phase,0.);
        assert(redirect.Reach==phase.Reach && redirect.Lift==phase.Lift);
        const auto stopped=Contact(0.,0.,!flight,i,phase,.18);
        assert(stopped.Reach==0. && stopped.Lift==0.);
        assert(std::abs(foot.Reach)<=.501 && foot.Lift>=0. && foot.Lift<=1.);
        for (double grade:{-.28,-.1,0.,.1,.28})
        {
            const bool back=i>=2;
            const double x=(back?-.325:.4)+foot.Reach*(flight?.51:.43);
            const double z=.035+grade*x+(flight?.19:.083)*foot.Lift;
            Wilds::Articulation leg;
            assert(Leg(back,x,z,.60+grade*(back?-.384:.384),leg));
            const auto bones=Wilds::Bones(Wilds::Deer,back);
            assert(std::abs((leg.Middle-leg.Root).Length()-bones.Upper)<1.e-6);
            assert(std::abs((leg.Middle-leg.Ankle).Length()-bones.Lower)<1.e-6);
        }
    }
    std::printf("PASS 96 glades, %d browses, %d two-person escapes, %d blocked routes, closest spacing %.3f m\n",moves,escapes,blocked,worst);
}
