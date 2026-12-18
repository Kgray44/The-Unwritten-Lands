// Standalone C++17 check. Build this translation unit with EXPLORER_TEST_MAIN.
#if defined(EXPLORER_TEST_MAIN)
#include "../ExplorerDynamics.h"

#include <cassert>
#include <cstdio>
#include <limits>

int main()
{
    using namespace ExplorerDynamics;
    const double Invalid = std::numeric_limits<double>::quiet_NaN();
    for (int Rate : {24,30,60,90,120,240})
    {
        for (double Phase : {0.,3.749,7.498,11.247,13.69})
        {
            FIdleAttention Old=FIdleAttention::Sample(0.,Phase);
            double Peak=0.;
            bool Led=false;
            for (int I=1;I<=Rate*96;++I)
            {
                const auto A=FIdleAttention::Sample(double(I)/Rate,Phase);
                assert(std::abs(A.EyesX)<=6.401 && std::abs(A.EyesY)<=3.101);
                assert(std::abs(A.HeadX)<=5.301 && std::abs(A.HeadY)<=2.601);
                assert(std::abs(A.Chest)<=1.851 && std::abs(A.Lift)<=.851 && std::abs(A.Sway)<=.931);
                assert(std::abs(A.HeadX-Old.HeadX)*Rate<17.4);
                assert(std::abs(A.Chest-Old.Chest)*Rate<4.9);
                if (std::abs(A.EyesX)>4. && A.HeadX==0. && A.Chest==0.) Led=true;
                Peak=std::max(Peak,std::abs(A.HeadX));
                Old=A;
            }
            assert(Led && Peak>4.8);
        }
    }
    assert(FIdleAttention::Sample(Invalid,0.).HeadX==0.);
    std::printf("EXPLORER_ATTENTION PASS rates=6 phases=5 eye lead, angular limits and transitions\n");
    for (const bool ShakeHands : {false,true})
    {
        const double End=ShakeHands ? FHandshake::Duration : FContactMotion::FiveDuration;
        for (int Rate : {24,30,60,90,120,240})
        {
            for (const bool AtRest : {false,true})
            {
                double Interval=0., Alpha=1.;
                assert(FContactMotion::Withdraw(.01,AtRest,true,Interval,Alpha)==0. && Interval==0.);
                for (int Step=1;Step<=Rate;++Step)
                {
                    const bool Quiet=Step==1 ? AtRest : ((Step/2)%2==0);
                    const double Age=double(Step)/Rate;
                    const double Next=FContactMotion::Withdraw(Age,Quiet,Age>.13,Interval,Alpha);
                    assert(Interval==(AtRest ? .39 : .22) && Next<=Alpha && Next>=0.);
                    assert(FContactMotion::Withdraw(Age*.5,!Quiet,false,Interval,Next)==Next);
                    if (Age>=Interval) assert(Next==0.);
                    Alpha=Next;
                }
                assert(Alpha==0.);
            }
            int Impact=0;
            bool Stagger=false;
            for (int I=0;I<=int(Rate*(End+.2));++I)
            {
                const double T=double(I)/Rate;
                const auto A=FContactMotion::Sample(T,ShakeHands,true);
                const auto B=FContactMotion::Sample(T,ShakeHands,false);
                assert(A.Apart==B.Apart && A.Lift==B.Lift && A.Draw==-B.Draw);
                for(const auto& P : {A,B})
                {
                    for(double V:{P.Body,P.Open,P.Arm,P.Drive,P.Apart,P.Grip,P.Nod,P.Spring,P.Look})
                        assert(V>=0. && V<=1.);
                    if (T>=End) assert(P.Arm==0. && P.Body==0. && P.Open==0.);
                    if (P.Apart==0.) assert(P.Open==1. && P.Arm==1.);
                }
                if (A.Arm>B.Arm+.09) Stagger=true;
                if (A.Apart==0.) ++Impact;
            }
            assert(Stagger && Impact>=2);
            if (!ShakeHands) assert(Impact<=.085*Rate+1.);
        }
    }
    std::printf("EXPLORER_CONTACT PASS 6 rates, independent preparations, shared impact and rest\n");
    using Shake = FHandshake;
    for (double Time : {-1., Invalid, Shake::Duration, 20.})
    {
        const auto Pose=Shake::Sample(Time);
        assert(Pose.Apart==1. && Pose.Grip==0. && Pose.Lift==0.);
    }
    for (int Rate : {24,30,60,90,120,240})
    {
        double Last=0.,Low=0.,High=0.;
        for (int I=0; I<Rate*3; ++I)
        {
            const auto P=Shake::Sample(double(I)/Rate);
            assert(P.Apart>=0. && P.Apart<=1. && P.Grip>=0. && P.Grip<=1.);
            if (P.Grip>0. || std::abs(P.Lift)>1.e-6) assert(P.Apart==0.);
            assert(std::abs(Last-P.Lift)*Rate<28.);
            Last=P.Lift;
            Low=std::min(Low,Last);
            High=std::max(High,Last);
        }
        assert(Low < -2.9 && High > 3.3);
    }
    assert(Shake::Sample(1.13).Grip==1. && Shake::Sample(1.48).Grip==1.);
    std::printf("EXPLORER_HANDSHAKE PASS six rates, grip and withdrawal, 6.4 cm stroke\n");
    for (double Time : {-1., Invalid, Shake::Duration, 20.})
    {
        const auto Off=FGripGaze::Sample(Time,1.,4.,2.,12.,-37.);
        assert(Off.Yaw==0. && Off.Pitch==0. && Off.NearWeight==0.);
    }
    for (double Bad : {Invalid, -1., 0.})
        assert(FGripGaze::Sample(.42,Bad,4.,2.,12.,-37.).NearWeight==0.);
    assert(FGripGaze::Sample(.42,1.,4.,2.,Invalid,-37.).Pitch==0.);
    assert(FGripGaze::Sample(.42,1.,4.,2.,178.,-37.).Yaw==0.);
    for (int Rate : {10,15,24,30,60,120})
    {
        for (int Side : {-1,1})
        {
            const double Dt=1./Rate;
            double Pitch=0., Yaw=0., Lowest=0.;
            FEyeResponse Focus;
            for (int I=0; I<3*Rate; ++I)
            {
                const double T=I*Dt;
                const auto Look=FGripGaze::Sample(T,1.,Side*3.,1.,Side*12.,-37.);
                assert(Look.Pitch>=-13. && Look.Pitch<=8. && Look.NearWeight>=0. && Look.NearWeight<=1.);
                assert(Side*Look.Yaw>=0. && Side*Look.Yaw<=10.);
                const double S=-std::expm1(-Dt/.09);
                Pitch+=(Look.Pitch-Pitch)*S;
                Yaw+=(Look.Yaw-Yaw)*S;
                Focus.Update(.5,40.,106.-46.*Look.NearWeight,Dt,1.,1.);
                Lowest=std::min(Lowest,Pitch);
                if (T>=.44 && T<.56) assert(Pitch < -10. && Focus.Inward>.043);
                if (T>=1.1 && T<2.) assert(std::abs(Pitch-1.)<.25 && std::abs(Focus.Inward-.02873)<.0006);
            }
            assert(Lowest<-12. && std::abs(Pitch)<.04 && std::abs(Yaw)<.1);
        }
    }
    std::printf("EXPLORER_GLANCE PASS both sides, reach, contact, return and release, 10-120 Hz\n");
    // The face uses the same 3.046 cm half-separation as the fitted pivots.
    const double Rest = FEyeResponse::Rest;
    FEyeResponse Eyes;
    Eyes.Update(1., 46., 69., .1, 1., 1.);
    assert(Eyes.Radius >= .237 && Eyes.Radius < .25);
    assert(Eyes.Inward > .02 && Eyes.Inward < .05);
    const double Bright = Eyes.Radius;
    Eyes.Update(0., -12., 0., .20, 1., 1.);
    const double Darkening = Eyes.Radius - Bright;
    assert(Darkening > 0. && Eyes.Inward < .009);
    Eyes.Update(0., -12., 0., 30., 1., 1.);
    const double Dark = Eyes.Radius;
    assert(Dark > .43 && Dark < .46);
    Eyes.Update(1., 46., 0., .20, 1., 1.);
    assert(Dark-Eyes.Radius > 2.*Darkening);
    for (int Rate : {5,10,30,60,120})
    {
        FEyeResponse Partition, Single;
        for (auto* Item : {&Partition,&Single}) Item->Update(1., 60., 0., .1, 1., 1.);
        for (int i=0; i<Rate; ++i) Partition.Update(.04, 40., 100., 1./Rate, 1., 1.);
        Single.Update(.04, 40., 100., 1., 1., 1.);
        assert(std::abs(Single.Radius-Partition.Radius)<1.e-10);
        assert(std::abs(Single.Inward-Partition.Inward)<1.e-10);
        assert(Single.Inward>.030 && Single.Inward<.031);
        assert(Single.Radius>Bright && Single.Radius<Dark);
    }
    for (double Bad : {0., -1., Invalid})
    {
        FEyeResponse Initial;
        Initial.Update(1., 75., 80., Bad, 1., 1.);
        assert(Initial.Radius == Rest && Initial.Inward == 0.);
        Initial.Update(Bad, Bad, Bad, .1, 0., 0.);
        assert(Initial.Radius == Rest && Initial.Inward == 0.);
    }
    Eyes.Update(1., 12., .01, 3., 1., 1.);
    assert(Eyes.Inward<=.05 && Eyes.Inward>.049);
    Eyes.Update(Invalid, Invalid, Invalid, .1, Invalid, Invalid);
    assert(Eyes.Radius == Rest && Eyes.Inward == 0.);
    std::printf("EXPLORER_EYES PASS bright=%.3f dark=%.3f close/far, release, invalid, 5-120 Hz\n", Bright, Dark);
    assert(SoleDepth(false, 30., 0.)==0.);
    assert(SoleDepth(true, Invalid, 20.)==0.);
    assert(SoleDepth(true, 25., Invalid)==0.);
    assert(SoleDepth(true, 10000., 10020.)==0.);
    assert(SoleDepth(true, -12., -15.)==3.);
    FBootContact Boot;
    for (double Time : {0., -.1, .251, Invalid})
    {
        Boot.Record(15.);
        assert(Boot.Apply(.04, Time)==.04);
        assert(Boot.Apply(.04, .10)==.04);
    }
    for (double Dt : {1./15., .1, .15, .25})
    {
        Boot.Record(3.);
        Boot.Record(Invalid);
        Boot.Record(-1.);
        Boot.Record(.2);
        assert(Boot.Apply(0., Dt)==.09);
        assert(Boot.Apply(0., Dt)==0.);
        Boot.Record(12.);
        Boot.Record(4.);
        assert(Boot.Apply(.12, Dt)==.18);
        Boot.Record(22.);
        assert(Boot.Apply(.8, Dt)==.8);
    }
    std::printf("EXPLORER_BOOT PASS dry support, shallow and deep water, contact retention and expiry\n");
    // Distinct contacts with one material slot. The legacy parameter stays
    // equal to the stronger result even after a crossing or a dry interval.
    FBootPair Pair;
    float Left=0.f, Right=0.f;
    Pair.Record(false,7.);
    Pair.Record(true,1.);
    Pair.Record(true,Invalid);
    float Both=Pair.Sample(Left,Right,0.,.1,.16,.01,true);
    assert(Both==Right && Right==.18f && Left==.03f);
    Pair.Record(true,8.);
    Both=Pair.Sample(Left,Right,0.,.1,.16,.01,true);
    assert(Both==Left && Left==.18f && Right<.18f);
    Pair.Record(true,8.);
    Both=Pair.Sample(Left,Right,0.,.2,.16,.01,false);
    assert(Both==Left && Left<.18f);
    float DryLeft=Left;
    Pair.Sample(Left,Right,0.,.1,.16,.01,true);
    assert(Left<DryLeft);
    Left=Right=0.f;
    Pair.Record(true,3.);
    Pair.Sample(Left,Right,0.,.35,.16,.01,true);
    assert(Left==0.f && Right==0.f);
    float Legacy=0.f;
    FBootContact Single;
    for(int i=0;i<240;++i)
    {
        double Rain=i>120 ? 1. : .0;
        double Step=(i%7==0) ? .08 : .12;
        double Depth=(i%11==0) ? (i%9) : 0.;
        double Uptake=i>200 ? 3. : .16;
        Single.Record(Depth);
        Pair.Record(i%2==0,Depth);
        Legacy=float(Wetness(Legacy,Rain,Step,Uptake,.03));
        Legacy=float(Single.Apply(Legacy,Step));
        Both=Pair.Sample(Left,Right,Rain,Step,Uptake,.03,true);
        assert(Both==Legacy && Both==std::max(Left,Right));
    }
    std::printf("EXPLORER_PAIR_BOOT PASS left, right, dry, expiry, disabled, 240 matched legacy samples\n");
    FBootPair Steps;
    FWetLine Edge;
    Steps.Record(false,6.44);
    Steps.Record(false,1.);
    Steps.Record(true,Invalid);
    Edge.Update(Steps,-4.,.1,.03,true);
    assert(Edge.Left==0. && Edge.Right==6.44);
    Edge.Update({},2.,.1,.03,true);
    assert(Edge.Left==2. && Edge.Right>6.4 && Edge.Right<6.44);
    Edge.Update({},21.,.1,.03,true);
    assert(Edge.Left==21. && Edge.Right==21.);
    Edge.Update({},99.,.1,.03,true);
    assert(Edge.Left==44. && Edge.Right==44.);
    Edge.Update({},0.,20.,.05,true);
    assert(Edge.Left<27. && Edge.Left==Edge.Right);
    Edge={};
    Edge.Update(Steps,Invalid,.35,.03,true);
    Edge.Update(Steps,0.,.1,.03,false);
    assert(Edge.Left==0. && Edge.Right==0.);
    Steps.Sample(Left,Right,0.,.1,.16,.01,true);
    Edge.Update(Steps,0.,.1,.03,true);
    assert(Edge.Left==0. && Edge.Right==0.);
    std::printf("EXPLORER_WELT PASS asymmetric contact, water mark, cap, drying, discard\n");
    assert(Wetness(-1, 0, 0, 1, 1) == 0);
    assert(Wetness(2, 0, 0, 1, 1) == 1);
    assert(Wetness(.5, 1, -1, 1, 1) == .5);
    assert(Wetness(.5, 1, Invalid, 1, 1) == .5);
    assert(Wetness(.5, Invalid, 1, 1, 1) == .5);
    assert(Wetness(.5, 1, 1, 0, 0) == .5);
    assert(Wetness(1, 0, 1e7, .16, .02) == 0);
    assert(Wetness(0, 1, 1e7, .16, 0) == 1);
    assert(std::abs(Wetness(0, 1, 1e7, .16, .02) - 8./9.) < 1e-12);
    assert(Wetness(0, .5, 1e-13, .16, .02) > 0);
    int Trials = 0;
    double Worst = 0.;
    for (int Hz : {15, 30, 60, 120, 240})
    for (double Rain : {0., .1, .6, 1.})
    for (double Initial : {0., .3, 1.})
    {
        double Wet = Initial;
        for (int Step = 0; Step < 12*Hz; ++Step)
        {
            Wet = Wetness(Wet, Rain, 1./Hz, .16, .02);
            assert(Wet >= 0. && Wet <= 1.);
        }
        Worst = std::max(Worst, std::abs(Wet - Wetness(Initial, Rain, 12., .16, .02)));
        ++Trials;
    }
    assert(Worst < 1e-12);
    for (int Hz : {15, 30, 60, 120})
    {
        FFootPlant Foot;
        int Contacts = 0;
        for (int I = 0; I <= Hz*4; ++I)
        {
            const double Z = 4. + 8. * (1. - std::cos(I*4.*3.141592653589793/Hz));
            Contacts += Foot.Update(Z, true, 1./Hz);
        }
        assert(Contacts == 8);
    }
    FFootPlant Foot;
    for (double Bad : {-12., Invalid})
    {
        assert(!Foot.Update(14, true, .02));
        assert(!Foot.Update(Bad, true, .02));
        assert(!Foot.Update(3, true, .02));
    }
    assert(!Foot.Update(18, true, .016));
    assert(!Foot.Update(3, false, .016));
    assert(!Foot.Update(3, true, .016));
    assert(!Foot.Update(18, true, .016));
    assert(!Foot.Update(3, true, .5));
    assert(ContactHeight(0., 1., 3.15)==7.);
    assert(ContactHeight(600., 1., 3.15)==7.);
    assert(ContactHeight(760., .98, 3.15)==7.);
    assert(ContactHeight(760., 1., 7.)==7.);
    assert(ContactHeight(760., 1., Invalid)==7.);
    assert(ContactHeight(760., 1., -1.)==3.);
    assert(std::abs(ContactHeight(680., 1., 3.15)-5.075)<1.e-6);
    const double Touch = ContactHeight(760.,1.,3.15);
    assert(std::abs(Touch-3.15)<1.e-6);
    for (int Hz : {24, 30, 60, 120})
    {
        FFootPlant Runner;
        int Hits=0;
        for (int I=0; I<=4*Hz; ++I)
        {
            const double Z=1.35+19.*(1.-std::cos(I*4.*3.141592653589793/Hz));
            if (Runner.Update(Z, true, 1./Hz, Touch))
            {
                assert(Z<=3.15);
                ++Hits;
            }
        }
        assert(Hits==8);
    }
    FFootPlant Sprint;
    for (double Z : {18., 9.8, 6.9, 4.9})
        assert(!Sprint.Update(Z, true, 1./60., Touch));
    assert(Sprint.Update(3., true, 1./60., Touch));
    assert(!Sprint.Update(1.9, true, 1./60., Touch));
    assert(!Sprint.Update(18., true, 1./60., Touch));
    assert(!Sprint.Update(2., true, 1./60., Invalid));
    assert(!Sprint.Update(2., true, 1./60., Touch));
    assert(Cadence(430., 500., 1.2, true) == 1.);
    assert(Cadence(760., 500., 1.2, true) == 1.2);
    assert(Cadence(760., 500., 1.2, false) == 1.);
    assert(Cadence(760., 0., 1.2, true) == 1.);
    // Hold either head tilt in still air. The projection of world down
    // onto local forward is -sin(pitch). After release the tips should
    // settle back to centre at every supported presentation frequency.
    using Spring = FHairSpring;
    assert(Spring::FreeLengthCm(1,0.,0.,0.)==0.);
    assert(Spring::FreeLengthCm(3,1.,0.,0.)==0.);
    assert(Spring::FreeLengthCm(0,Invalid,.4,.1)==0.);
    assert(Spring::FreeLengthCm(2,1.,Invalid,.1)==0.);
    assert(Spring::FreeLengthCm(2,1.,.4,Invalid)==0.);
    assert(Spring::FreeLengthCm(2,1.,1.,0.)==Spring::FreeLengthCm(2,1.,0.,1.));
    double WorstHold=0.,WorstRelease=0.;
    for (int Hz : {24,30,60,90,120,240})
    for (int Group=0; Group<3; ++Group)
    for (int Side : {-1,1})
    for (double Wet : {0.,.5,1.})
    {
        const Spring SpringAtRest(Group,Wet,0.);
        const double Amount=Spring::FreeLengthCm(Group,.86,Wet,.76);
        const double Projection=-Side*std::sin(20.*3.141592653589793/180.);
        const double Target=std::clamp(Projection*Amount,-1.6,1.6);
        double D=0.,R=0.;
        for (int I=0; I<Hz; ++I)
        {
            SpringAtRest.Advance(D,R,Target,1./Hz);
            assert(Side*D<0. && std::abs(D)<=std::abs(Target)+1.e-9);
        }
        WorstHold=std::max(WorstHold,std::abs(D-Target));
        if (Hz==60 && Side==1 && Group<2 && Wet!=.5)
            std::printf("TILT group=%d wet=%.1f target_cm=%.4f held_cm=%.4f\n",Group,Wet,Target,D);
        for (int I=0; I<Hz; ++I) SpringAtRest.Advance(D,R,0.,1./Hz);
        WorstRelease=std::max(WorstRelease,std::abs(D));
    }
    assert(WorstHold<.002 && WorstRelease<.002);
    std::printf("EXPLORER_TILT PASS 108 holds, error_cm=%.6f release_cm=%.6f\n",WorstHold,WorstRelease);
    // Dry and soaked cuts in the same gust. Compare half a second of
    // exposure and half a second of release, also at the film timestep.
    double Reference[3][2]{};
    for (int Hz : {24,30,60,90,120,240})
    for (int Group=0; Group<3; ++Group)
    for (int Wet=0; Wet<2; ++Wet)
    {
        const FHairSpring Spring(Group,Wet,1.);
        double Shift=0., Rate=0.;
        const double Goal=std::min(Spring.Reach,8.*Spring.Catch);
        for (int I=0;I<Hz/2;++I) Spring.Advance(Shift,Rate,Goal,1./Hz);
        assert(Shift>0. && Shift<=Goal && Shift<=2.5);
        if (Hz==24) Reference[Group][Wet]=Shift;
        assert(std::abs(Shift-Reference[Group][Wet])<1.e-10);
        if (Wet) assert(Shift<Reference[Group][0]*.5);
        for (int I=0;I<Hz/2;++I) Spring.Advance(Shift,Rate,0.,1./Hz);
        assert(Shift>=0. && Shift<.07);
        for (int I=0;I<Hz;++I) Spring.Advance(Shift,Rate,-Goal,1./Hz);
        assert(Shift<-.99*Goal && Shift>=-Goal);
    }
    assert(FHairSpring(0,0.,0.).Catch==0.);
    // Simulate opposite temples on a 52-degree turn without any airflow.
    // Accelerate into the look, hold, then ease back to the starting pose.
    for (int Group : {0,1,2})
    {
        double PeakDry=0., PeakWet=0.;
        for (int Hz : {240,120,90,60,30,24})
        for (int Wet : {0,1})
        {
            const double Dt=1./Hz;
            TTurnLag<double> A,B;
            const FHairSpring Spring(Group,Wet,1.);
            double X=0., V=0., Min=0., Max=0., First=0.;
            auto Ease=[](double T){ T=std::clamp(T,0.,1.);return T*T*(3.-2.*T); };
            for (int I=0;I<Hz*4;++I)
            {
                const double T=I*Dt;
                const double Offset=8.*std::sin(.90757*(Ease((T-.2)/.56)-Ease((T-1.8)/.56)));
                const double Kick=A.Impulse(Offset,Dt,.86,Wet,.76,false);
                assert(B.Impulse(-Offset,Dt,.86,Wet,.76,false)==-Kick);
                V+=Kick;
                Spring.Advance(X,V,0.,Dt);
                if (T<.48) First=std::min(First,X);
                Min=std::min(X,Min);
                Max=std::max(X,Max);
                if (T>1.65 && T<1.8) assert(std::abs(X)<.014);
                assert(std::abs(X)<1.);
            }
            assert(First<-.024 && Min<-.05 && Max>.05 && std::abs(X)<.001);
            const double Excursion=std::max(-Min,Max);
            double& ReferencePeak=Wet ? PeakWet : PeakDry;
            if (Hz==240) ReferencePeak=Excursion;
            assert(std::abs(Excursion-ReferencePeak)<.020);
            if (Wet) assert(PeakWet<PeakDry);
            if (Hz==24 || Hz==60)
                std::printf("TURN group=%d hz=%d wet=%d range=%.4f..%.4f cm\n",Group,Hz,Wet,Min,Max);
        }
    }
    TTurnLag<double> Lag;
    assert(Lag.Impulse(1.,.02,1.,0.,1.,false)==0.);
    assert(Lag.Impulse(2.,.02,1.,0.,1.,false)==0.);
    assert(Lag.Impulse(3.,.02,1.,0.,1.,false)==0.);
    assert(Lag.Impulse(4.,.02,1.,0.,1.,false)==0.);
    assert(Lag.Impulse(4.,.02,1.,0.,1.,false)==50.);
    assert(std::abs(Lag.Impulse(5.,.02,1.,1.,1.,false)+8.)<1.e-10);
    assert(std::abs(Lag.Impulse(5.,.02,1.,1.,1.,false)-8.)<1.e-10);
    for (double Step : {0.,.2,-1.,Invalid})
    {
        assert(Lag.Impulse(100.,Step,1.,0.,1.,false)==0.);
        assert(Lag.Impulse(0.,.02,1.,0.,1.,false)==0.);
        assert(Lag.Impulse(10.,.02,1.,0.,1.,false)==0.);
    }
    assert(Lag.Impulse(900.,.01,1.,0.,1.,true)==0.);
    assert(Lag.Impulse(1.,.01,1.,0.,1.,false)==0.);
    assert(Lag.Impulse(3.,.01,1.,0.,1.,false)==0.);
    assert(Lag.Impulse(5.,.01,0.,0.,1.,false)==0.);
    assert(Lag.Impulse(1.,.01,1.,0.,1.,false)==0.);
    for (int Hz : {24,60})
    {
        double Step=1./Hz;
        assert(!HeadCut(std::cos(2.*3.14159*Step)));
        assert(!HeadCut(-std::cos(2.*3.14159*Step)));
        assert(HeadCut(0.) && HeadCut(.7071) && HeadCut(-.7071));
        assert(Lag.Impulse(8.,Step,.86,0.,1.,HeadCut(.7071))==0.);
        assert(Lag.Impulse(-8.,Step,.86,0.,1.,false)==0.);
        assert(Lag.Impulse(-7.,Step,.86,0.,1.,false)==0.);
    }
    std::printf("EXPLORER_TURN PASS reset, sudden correction, hold, release and reversal\n");
    std::printf("EXPLORER_HAIR PASS rates=6 groups=3 dry_cm=%.3f soaked_cm=%.3f\n",
                Reference[0][0],Reference[0][1]);
    double Peak = 0.;
    for (int Hz : {15, 30, 60, 90, 120, 240})
    {
        FBalance Posture;
        auto advance = [&](int Frames, double Along, double Across, double Grade, bool Ground, double Z)
        {
            for (int I=0; I<Frames; ++I)
            {
                Posture.Update(1./Hz, 600., Along, Across, Z, Grade, Ground);
                assert(Posture.Pitch>=-10. && Posture.Pitch<=5. && std::abs(Posture.Roll)<=6.);
            }
        };
        advance(Hz, 2200., 590., 12., true, 0.);
        assert(Posture.Pitch < -6. && Posture.Roll > 2.);
        advance(Hz, -2000., -590., -15., true, 0.);
        assert(Posture.Pitch>2. && Posture.Roll<-2.);
        advance(1, 0., 0., 0., false, 500.);
        advance(Hz, 0., 0., 0., false, -610.);
        assert(std::abs(Posture.Pitch)<.01);
        advance(Hz/15, 0., 0., 0., true, 0.);
        assert(Posture.Pitch < -4.);
        if (Peak) assert(std::abs(Posture.Pitch-Peak)<.0001);
        Peak = Posture.Pitch;
        for (int I=0;I<Hz;++I) Posture.Update(1./Hz, 0., 0., 0., 0., 0., true);
        assert(std::abs(Posture.Pitch)<.001 && std::abs(Posture.Roll)<.001);
        Posture.Update(.35, 520., 320., 120., -500., 3., false);
        assert(!Posture.Primed && Posture.Pitch==0.);
        Posture.Update(.02, 520., Invalid, 120., -500., 3., false);
        assert(!Posture.Primed && Posture.Roll==0.);
    }
    std::printf("EXPLORER_BALANCE PASS rates=6 landing=%.4f degrees\n", Peak);
    std::printf("EXPLORER_DYNAMICS PASS wetness_trials=%d worst_error=%.3g contact_rates=4\n", Trials, Worst);
}
#endif
