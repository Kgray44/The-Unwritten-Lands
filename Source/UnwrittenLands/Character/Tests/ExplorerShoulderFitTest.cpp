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

#if defined(EXPLORER_TAILOR_TEST)
// Diagnostic only. A stock rigid mount offset from the raised shoulder
// is a stress control, not the live guided webbing or a clothing decision.
static float CapsuleGap(Point p,Point start,Point end,float radius)
{
    const Point line=end-start;
    const float t=std::clamp((p-start).Dot(line)/line.Square(),0.f,1.f);
    return Error(p,start+line*t)-radius;
}

template<class Vertices>
static void ReachOverhead(const Vertices& leather)
{
    for (float size:{.86f,1.f,1.14f})
    {
        float rest=1.e6f,nearest=1.e6f,worst=0.f;
        int crossed=0,above=0,station=-1,step=-1;
        for (int side:{0,1})
        for (int i=0;i<=48;++i)
        {
            const float sign=side ? 1.f : -1.f;
            const float arc=3.14159265f*float(i)/48.f;
            const float torso=sign*arc,yaw=torso+sign*.20943951f*std::sin(arc);
            Frame::Arms arms{{{0,-19,-5},{0,-22,-34},{11,-22,-57},
                              {0,19,-5},{0,22,-34},{11,22,-57}}};
            const int j=side*3;
            const auto reach=[sign](float radians)
            {
                const float a=std::sin(radians);
                return Point{.6f*a,sign*.8f*a,-std::cos(radians)};
            };
            arms[j+1]=arms[j]+reach(arc*.8f)*29.f;
            arms[j+2]=arms[j+1]+reach(arc*.8f+.35f)*26.f;
            for (auto& v:arms) v=(v*size).Turn(std::cos(yaw),-std::sin(yaw));
            if (arms[j+2].z>arms[j].z) ++above;
            Frame pose;
            Point heading;
            assert(FitShoulders(arms,pose,heading));
            const auto world=[&](std::size_t index)
            {
                const auto v=leather.at(index).P;
                const Point mount{float(v.x),float(v.y),float(v.z-50.)};
                return mount.Turn(std::cos(torso),-std::sin(torso));
            };
            const auto bands=Tailor::SampleHarness(leather.size(),[&](std::size_t index)
            {
                return world(index).Turn(heading.x,heading.y);
            });
            assert(bands);
            bool overlap=false;
            for (int k=0;k<9;++k)
            for (int edge=0;edge<4;++edge)
            {
                const auto p=bands->Side[side][k][edge];
                const int index=side*2880+(k==8 ? 7*48+1 : k*48)+edge*12;
                for (int limb=0;limb<2;++limb)
                {
                    const auto& s=pose.Sleeves[side*2+limb];
                    const float gap=CapsuleGap(p,s.Start,s.Start+s.Axis,s.Radius);
                    const float reference=CapsuleGap(world(index),arms[j+limb],
                        arms[j+limb+1],limb ? 8.5f : 10.f);
                    worst=std::max(worst,std::abs(gap-reference));
                    if (i==0) rest=std::min(rest,gap);
                    if (gap<nearest) { nearest=gap; station=k; step=i; }
                    if (gap<0) overlap=true;
                }
            }
            if (overlap) ++crossed;
        }
        std::printf("overhead scale=%.2f above=%d/98 overlap=%d/98 rest_cm=%.3f min_gap_cm=%.3f station=%d step=%d frame_error_cm=%.6f\n",
            size,above,crossed,rest,nearest,station,step,worst);
        // Expect this deliberate mismatched mount to expose contact.
        assert(above==44 && crossed>0 && nearest<rest && worst<.0001f);
    }
}
#endif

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
    ReachOverhead(leather);
#endif
}
#endif
