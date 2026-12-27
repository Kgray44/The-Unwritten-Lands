// C++17. Synthetic arm poses, sampled independently of the cloth clock.
// Optional C++20 EXPLORER_TAILOR_TEST joins the actual stock Kestrel mesh
// and Tailor sampler. Supply Tailor/Fitting.h via the owner include root.
#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerDrape.h"
#include <cassert>
#include <cstdio>
#include <limits>
#if defined(EXPLORER_TAILOR_TEST)
#include "../../Kestrel/MechanicalWing.h"
#include <Tailor/Fitting.h>
#endif

using namespace ExplorerDrape;

static float Error(Point a,Point b)
{
    return std::sqrt((a-b).Square());
}

int main()
{
    float contacts=0.f,heading=0.f,wrong=0.f;
    int count=0;
#if defined(EXPLORER_TAILOR_TEST)
    namespace K=Kestrel::Mechanical;
    const auto folded=K::Pose(Kestrel::StockRig(),0.);
    auto rig=K::Harness(folded,K::HarnessBody{});
    const auto& leather=K::At(rig,K::Surface::Leather).Vertices;
    float crown=0.f;
#endif
    Frame pose;
    Point forward;
    for (float size:{.86f,1.f,1.14f})
    for (float side:{-1.f,1.f})
    for (int i=0;i<=48;++i)
    {
        const float arc=3.14159265f*float(i)/48.f;
        const float lean=side*std::sin(arc),c=std::cos(side*arc),s=std::sin(side*arc);
        Frame::Arms local{{
            {0,-19,-5-4*lean},{-4,-22,-35},{18,-17,-53},
            {0,19,-5+4*lean},{8+17*lean,22,-29},{29,14,-40+15*lean}}};
        Frame::Arms offsets;
        for (int j=0;j<6;++j)
        {
            local[j]=local[j]*size;
            offsets[j]=local[j].Turn(c,-s);
        }
        assert(FitShoulders(offsets,pose,forward));
        heading=std::max(heading,Error(forward,{c,s,0}));
        assert(!pose.Shirt && !pose.Collar && pose.SeamSin==0 && pose.SeamCos==1);
        assert(std::abs(pose.ShoulderTilt-std::clamp(8.f*lean*size*.42f,-4.f,4.f))<.0001f);
        for (int j=0;j<4;++j)
        {
            const auto& sleeve=pose.Sleeves[j];
            const int k=j+j/2;
            assert(sleeve.Radius==(j%2 ? 8.5f : 10.f));
            contacts=std::max({contacts,Error(sleeve.Start,local[k]),
                Error(sleeve.Start+sleeve.Axis,local[k+1])});
        }
        // Negative control: sampling in the runner's less twisted free
        // panel frame instead can put the wrist on the wrong side of a strap.
        const float delta=lean*.55850536f;
        const auto panel=offsets[5].Turn(std::cos(side*arc-delta),std::sin(side*arc-delta));
        wrong=std::max(wrong,Error(panel,local[5]));
#if defined(EXPLORER_TAILOR_TEST)
        // Move the stock mount and the character around the same heading.
        // Use the owner's 50 cm neck offset, with no inferred alternate fit.
        const auto bands=Tailor::SampleHarness(leather.size(),[&](std::size_t j)
        {
            const auto v=leather.at(j).P;
            const Point relative{float(v.x),float(v.y),float(v.z-50.)};
            return relative.Turn(c,-s).Turn(forward.x,forward.y);
        });
        assert(bands);
        for (int j=0;j<2;++j)
        {
            const auto& a=bands->Side[j].back();
            const Point center=(a[0]+a[1]+a[2]+a[3])*.25f;
            crown=std::max(crown,Error(center,{1.f,j ? 22.f : -22.f,3.f}));
        }
#endif
        ++count;
    }
    for (int fault=0;fault<9;++fault)
    {
        Frame::Arms bad{{{0,-20,-4},{0,-20,-33},{20,-20,-49},
                         {0,20,-4},{0,20,-33},{20,20,-49}}};
        assert(FitShoulders(bad,pose,forward));
        if (fault<6) bad[fault].x=std::numeric_limits<float>::quiet_NaN();
        else if (fault==6) bad[3]=bad[0];
        else if (fault==7) bad[1]=bad[0];
        else bad[5]=bad[4];
        assert(!FitShoulders(bad,pose,forward));
        assert(forward.Square()==0.f);
        for (const auto& sleeve:pose.Sleeves) assert(sleeve.Radius==0.f);
    }
    std::printf("fitting poses=%d invalid=9 heading_error=%.8f sleeve_cm=%.6f wrong_basis_cm=%.3f\n",
        count,heading,contacts,wrong);
    assert(count==294 && heading<1.e-6f && contacts<.0001f && wrong>10.f);
#if defined(EXPLORER_TAILOR_TEST)
    std::printf("Tailor two stock Kestrel shoulder crowns in moving frame max_cm=%.6f\n",crown);
    assert(crown<.0001f);
#endif
}
#endif
