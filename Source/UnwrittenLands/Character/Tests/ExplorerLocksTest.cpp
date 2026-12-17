#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerLocks.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <limits>

namespace
{
using namespace ExplorerLocks;

void Capture(const Rig& Hair,int I)
{
    std::printf("sample %d",I);
    for (int K=0; K<Rig::Count; ++K)
    {
        const auto P=Hair.SurfacePoint(K);
        std::printf(" %.6f %.6f %.6f",P.X,P.Y,P.Z);
    }
    std::puts("");
}

void Turn(Pose& P,double T)
{
    const double A=.74*std::sin(3.*T), B=.38*std::sin(4.*T);
    P.Front={std::cos(A)*std::cos(B),std::sin(A)*std::cos(B),std::sin(B)};
    P.Right={-std::sin(A),std::cos(A),0.};
    P.Up={-std::cos(A)*std::sin(B),-std::sin(A)*std::sin(B),std::cos(B)};
    P.Origin={60.*T,2.*std::sin(T*6.),2.*std::sin(9.*T)};
}

void SteadyFlow()
{
    constexpr int Tip=Rig::Layer+5*Rig::Width+12;
    for (int Wet : {0,1})
    {
        Rig Hair;
        Rig::Inputs In;
        In.Moisture=.4*Wet;
        for (auto& Wind:In.Wind) Wind={10.,0.,0.};
        Hair.Advance(In,1./24.,true);
        double High=-10.,Low=10.;
        for (int i=0;i<120;++i)
        {
            Hair.Advance(In,1./24.,false);
            if (i<48) continue;
            const double Y=Hair.SurfacePoint(Tip).Y;
            High=std::max(High,Y);
            Low=std::min(Low,Y);
        }
        std::printf("Tailwind moisture=%.2f steady nape travel %.4f cm\n",In.Moisture,High-Low);
        assert(High-Low>(Wet ? .36 : .76));
    }
}

void PartingWind()
{
    // With the wearer still the shared crown and sides must keep
    // responding after the first push. Check the filtered surface that
    // the material sees, including the layer underneath the loose ends.
    double Dry[6]{};
    for (double Wind: {10.,0.})
    for (double Wet: {0.,.4,1.})
    {
        Rig Hair;
        Rig::Inputs In;
        In.Moisture=Wet;
        for (auto& V:In.Wind) V={Wind,0.,0.};
        constexpr int R=4*Rig::Width;
        double High[6]{}, Low[6]{};
        Hair.Advance(In,1./24.,true);
        for (int I=0;I<144;++I)
        {
            Hair.Advance(In,1./24.,false);
            if (I<48) continue;
            const double P[]={Hair.SurfacePoint(0).Z,
                Hair.SurfacePoint(R+6).Y,Hair.SurfacePoint(R+18).Y,
                Hair.SurfacePoint(Rig::Layer+R+6).Y,Hair.SurfacePoint(Rig::Layer+R+18).Y,
                Hair.SurfacePoint(Rig::Layer+5*Rig::Width+12).Y};
            for (int J=0;J<6;++J)
            {
                if (I==48) High[J]=Low[J]=P[J];
                High[J]=std::max(High[J],P[J]);
                Low[J]=std::min(Low[J],P[J]);
            }
        }
        std::printf("AIR %.1f wet=%.1f crown Z, inner and outer sides Y, nape Y (cm)",Wind,Wet);
        for (int J=0;J<6;++J)
        {
            const double D=High[J]-Low[J];
            std::printf(" %.4f",D);
            if (Wind==0.) assert(D<.0001);
            else
            {
                assert(D>(J==0 ? .10 : .20));
                if (Wet==0.) Dry[J]=D;
                else assert(D<Dry[J]);
            }
        }
        std::puts("");
    }
}

void NapeGust()
{
    // Inspect the same filtered positions sent to the material. A shared
    // translation of both layers cannot count as tip separation.
    constexpr int Rear=(Rig::Rings-1)*Rig::Width+Rig::Width/2;
    double Pole[2]{}, Split[2]{};
    Rig Hair;
    for (int Wet : {0,1})
    {
        Rig::Inputs In;
        In.Moisture=Wet;
        constexpr double Dt=1./60.;
        Hair.Advance(In,Dt,true);
        for (int I=0;I<120;++I) Hair.Advance(In,Dt,false);
        const Vec Crown=Hair.SurfacePoint(0);
        const auto Separation=[&] {
            return Hair.SurfacePoint(Rear+Rig::Layer).Z-Hair.SurfacePoint(Rear).Z;
        };
        const double Rest=Separation();
        for (auto& Wind:In.Wind) Wind={6.,0.,0.};
        for (int I=0;I<30;++I)
        {
            Hair.Advance(In,Dt,false);
            Pole[Wet]=std::max(Pole[Wet],Hair.SurfacePoint(0).Z-Crown.Z);
            Split[Wet]=std::max(Split[Wet],Separation()-Rest);
        }
        std::printf("NAPE wet=%d peak crown lift=%.4f cm outer lift over base=%.4f cm\n",
                    Wet,Pole[Wet],Split[Wet]);
        for (auto& Wind:In.Wind) Wind={};
        for (int I=0;I<120;++I) Hair.Advance(In,Dt,false);
        assert(std::abs(Separation()-Rest)<.001);
        assert((Hair.SurfacePoint(0)-Crown).Squared()<1.e-6);
    }
    assert(Pole[0]>.08 && Split[0]>.16);
    assert(Pole[1]<Pole[0]*.5 && Split[1]<Split[0]*.5);
}
}

int main(int argc,char** argv)
{
    const bool Dump=argc==2 && std::strcmp(argv[1],"--samples")==0;
    using namespace ExplorerLocks;
    NapeGust();
    SteadyFlow();
    PartingWind();
    for (int Hz : {15,24,30,60,120,240})
        assert(Rig::Substeps(double(float(1./Hz)))==std::max(1,120/Hz));
    for (int Hz : {15,24,30,60,90,120,240})
    {
        Cadence Clock;
        double Time=0.;
        int Solves=0;
        for (int I=0; I<Hz*3-1; ++I)
        {
            const double Dt=Clock.Consume(double(float(1./Hz)),true);
            if (Dt>0.)
            {
                ++Solves;
                assert(Dt<=.067);
                Time+=Dt;
            }
        }
        const double Return=Clock.Consume(double(float(1./Hz)),false);
        assert(Return>0. && Clock.Held==0. && std::abs(Time+Return-3.)<.00001);
        assert(Solves==3*std::min(30,Hz)-1);
    }
    Rig Hair;
    Rig::Inputs In;
    assert(!Hair.Advance(In,.016,true));
    assert(Hair.Advance(In,.016,false));
    for (const auto& N: Hair.Nodes) assert(N.Shift.Squared()==0.);
    double Reference[2][Rig::Count]{};
    for (int Hz : {240,120,90,60,30,24,15})
    for (int Wet : {0,1})
    {
        In={};
        In.Moisture=Wet;
        for (Vec& Wind:In.Wind) Wind={6.,3.,0.};
        Hair.Advance(In,1./Hz,true);
        for (int I=0;I<Hz*2;++I) assert(Hair.Advance(In,1./Hz,false));
        double Min=100.,Max=0.,Diff=0.;
        for (int I=0; I<Rig::Count; ++I)
        {
            // The soaked cut hangs lower in Z even without wind. Compare
            // its displacement in the horizontal plane of the gust.
            const auto& P=Hair.Nodes[I].Shift;
            const double D=std::hypot(P.X,P.Y);
            assert(D>.025 && D<=3.35);
            if (Hz==240) Reference[Wet][I]=D;
            Diff=std::max(Diff,std::abs(D-Reference[Wet][I]));
            if (Wet) assert(D<Reference[0][I]+.02);
            Min=std::min(Min,D);
            Max=std::max(Max,D);
        }
        assert(Diff<.003);
        if (Hz==60)
        {
            std::printf("STEADY wet=%d min=%.4f max=%.4f drift=%.6f\n",Wet,Min,Max,Diff);
            if (Dump) Capture(Hair,Wet);
        }
        In={};
        for (int I=0;I<Hz*2;++I) Hair.Advance(In,1./Hz,false);
        for (const auto& N: Hair.Nodes) assert(N.Shift.Squared()<1.e-6);
        for (int I=0;I<Hz*3;++I)
        {
            Turn(In.Head,double(I)/Hz);
            In.Moisture=Wet;
            Hair.Advance(In,1./Hz,false);
            for (int K=0;K<Rig::Count;++K)
            {
                const auto& N=Hair.Nodes[K];
                const auto P=Hair.SurfacePoint(K);
                assert(P.Finite() && P.Squared()<=11.5);
                if (K%Rig::Layer<Rig::Width)
                    assert((P-Hair.Crown).Squared()==0.);
                if (K%Rig::Layer/Rig::Width>=4)
                {
                    const int J=K%Rig::Width;
                    if (J==3 || J==4) assert(P.Y>=-.320001);
                    if (J==Rig::Width-3 || J==Rig::Width-4) assert(P.Y<=.320001);
                }
                assert(N.Shift.Finite() && N.Velocity.Finite());
                assert(N.Shift.Squared()<=11.5 && N.Velocity.Squared()<=4225.01);
                assert(N.Shift.Dot(Hair.Shape[K].Normal)>=-.34001*Hair.Shape[K].Flex);
            }
            if (Hz==60 && I%6==0 && Dump) Capture(Hair,10+100*Wet+I/6);
        }
        assert(Hair.Nodes[0].Shift.Squared()>.000001);
        In.Head.Origin.X+=200.;
        assert(!Hair.Advance(In,1./Hz,false));
        for (int K=0; K<Rig::Count; ++K)
            assert(Hair.SurfacePoint(K).Squared()==0.);
    }
    In={};
    Hair.Advance(In,.016,true);
    In.Head.Front={-1.,0.,0.}; In.Head.Right={0.,-1.,0.};
    assert(!Hair.Advance(In,.016,false));
    In.Head.Origin.Y=std::numeric_limits<double>::quiet_NaN();
    assert(!Hair.Advance(In,.016,false));
    assert(!Hair.Advance({},.2,false));
    std::puts("PASS 336 coupled nodes, wind, rain, release, tilted turns, resets and 15-240 Hz");
}
#endif
