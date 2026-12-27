// C++20. Exercise actual stock Kestrel geometry with synthetic moving
// shoulder/thigh guides. The native mount still needs a post-tick sample.
#if defined(EXPLORER_TEST_MAIN)
#include "../../Kestrel/MechanicalWing.h"
#include <cassert>
#include <cstdio>

using Kestrel::Vec;
using namespace Kestrel::Mechanical;

static Vec Mount(Vec p,double angle,double drop)
{
    const auto f=Kestrel::Basis({angle,.35*drop,.12*std::sin(angle)});
    return f.Chord*p.x+f.Span*p.y+f.Normal*p.z+Vec{0,0,-40.*drop};
}

static Vec Centre(const Mesh& strap,int segment,bool end=false)
{
    // Four thickness faces, each a two-sided quad. Average the actual
    // corners of the submitted cross section, including the final ring.
    Vec sum{};
    for (int j=0;j<4;++j)
        sum=sum+strap.Vertices.at(48*segment+12*j+int(end)).P;
    return sum*.25;
}

int main()
{
    const auto pose=Pose(Kestrel::StockRig(),0.);
    assert(pose.Valid && !Pose(Kestrel::StockRig(),-1.).Valid);
    auto wing=Wing(pose);
    double rear=1.e9,board=0.,web=0.,legs=0.,gap=0.,detached=0.;
    for (const auto& v:At(wing,Surface::Timber).Vertices)
        rear=std::min(rear,(v.P-RearAnchor(pose)).Length());
    for (int i=0;i<=48;++i)
    {
        const double t=i/48.,angle=t*Kestrel::Pi,drop=std::sin(angle);
        HarnessBody body;
        for (int s=0;s<2;++s)
        {
            body.Shoulder[s][2].x+=std::sin(2.*angle+s)*5.;
            body.Leg[s][3].x+=drop*21.;
            body.Leg[s][3].z+=drop*13.;
        }
        auto harness=Harness(pose,body);
        const auto& leather=At(harness,Surface::Leather);
        const auto& timber=At(harness,Surface::Timber);
        assert(leather.Vertices.size()==5760 && timber.Vertices.size()>=180);
        for (int s=0;s<2;++s)
        {
            const int offset=s*60;
            auto distance=[&](Vec a,Vec b){return (Mount(a,angle,drop)-Mount(b,angle,drop)).Length();};
            web=std::max(web,distance(Centre(leather,offset+8),body.Shoulder[s][2]));
            legs=std::max(legs,distance(Centre(leather,offset+28+12),body.Leg[s][3]));
            board=std::max({board,distance(Centre(leather,offset),body.Shoulder[s][0]),
                distance(Centre(leather,offset+27,true),body.Shoulder[s][7]),
                distance(Centre(leather,offset+28),body.Leg[s][0]),
                distance(Centre(leather,offset+59,true),body.Leg[s][8])});
        }
        // Folding links end at the actual spar or keel, in board space.
        const auto supports=Supports(pose);
        for (int s=0;s<3;++s)
        {
            const Vec hinge=s==2 ? SpineHinge(pose) : Skin(pose,s,0,.52,0.);
            const Vec expected=SupportCollar(pose)+hinge;
            gap=std::max(gap,(Mount(supports[s].Tip,angle,drop)-Mount(expected,angle,drop)).Length());
            detached=std::max(detached,(Mount(supports[s].Tip,angle,drop)-expected).Length());
        }
    }
    std::printf("49 poses guide_cm board=%.6f shoulders=%.6f loops=%.6f folded_links=%.6f nearest_rear_timber=%.3f rigid_control=%.3f\n",
        board,web,legs,gap,rear,detached);
    assert(board<1.e-5 && web<1.e-5 && legs<1.e-5 && gap<1.e-5 && rear<=3. && detached>10.);
}
#endif
