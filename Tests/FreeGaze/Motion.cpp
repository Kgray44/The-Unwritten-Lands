#include "../../Source/UnwrittenLands/Camera/GazeMotion.h"
#include "../../Source/UnwrittenLands/Camera/GazeOptions.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace FreeGaze;

int main()
{
    for (int Hz : {24,30,60,90,120,165})
    {
        // A camera already travelling at sprint speed must decelerate
        // through a stop without a velocity cut, rebound or moving aim.
        const double Dt=1./Hz;
        FFollowAxis Follow;
        double Error=0.;
        for (int I=0; I<Hz; ++I) Error=Follow.Advance(Error,760.*Dt,22.,Dt,48.);
        assert(std::abs(Error+760./22.)<.001 && std::abs(Follow.Velocity-760.)<.01);
        const double Peak=Error;
        auto Ahead=Follow;
        const double Tenth=Ahead.Advance(Peak,0.,22.,.1,48.);
        assert(Tenth<-.8 && Tenth>-1.6);
        for (int I=0; I<Hz; ++I)
        {
            const double Before=Error;
            Error=Follow.Advance(Error,0.,22.,Dt,48.);
            assert(Error>=Before && Error<=0.);
        }
        assert(std::abs(Error)<.001);
        assert(Follow.Advance(20.,32.,0.,Dt,48.)==0. && Follow.Velocity==0.);
        assert(Follow.Advance(-15.,0.,10.,.7,48.)==0. && Follow.Velocity==0.);
        // Hold every channel but one at zero. Drive each speed with a
        // moving pose and repeat with constant support on wet ground.
        // A real change of pace tips the torso. Airborne relaxation and
        // braking recover continuously. Zero suppresses it immediately.
        FEyeMotion Sprint;
        auto FeedSprint=[&](double Speed,double Run,bool Air=false,double Seat=0.) {
            FStepContext Input{Run,0.,0.,0.,0.,Seat,false,Speed>0.};
            return Sprint.Sample(Dt,Speed,0.,!Air,Air,0.,0.,0.,{},Speed,0.,0.,Input);
        };
        for (int I=0; I<Hz; ++I) assert(FeedSprint(430.,1.)==0. && Sprint.Lean==0.);
        double Last=0.;
        for (int I=0; I<Hz; ++I)
        {
            const double Z=FeedSprint(760.,1.);
            assert(Z<Last && std::abs(Z-Last)<.6 && Sprint.Nod(0.)<0.);
            Last=Z;
        }
        assert(Sprint.Lean>.995 && Last<-3.78 && Sprint.Nod(0.)>=-1.1);
        const double RunEnd=Sprint.Lean;
        for (int I=0; I<Hz/2; ++I) FeedSprint(760.,1.,true);
        assert(Sprint.Lean>.28 && Sprint.Lean<.38);
        assert(FeedSprint(760.,0.)==0. && Sprint.Nod(0.)==0.);
        assert(FeedSprint(760.,1.,false,1.)==0. && Sprint.Lean==0.);
        for (int I=0; I<Hz; ++I) FeedSprint(760.,1.);
        for (int I=0; I<Hz*2; ++I)
        {
            const double Prev=Sprint.Lean;
            FeedSprint(0.,1.);
            assert(Sprint.Lean>=0. && Sprint.Lean<Prev);
        }
        assert(Sprint.Lean<.00001);
        std::printf("%d Hz sustained sprint %.4f\n",Hz,RunEnd);
        // Carry must need travel evidence. Prevent an input-only sprint,
        // a paused frame or a teleport from inventing a posture.
        for (int I=0; I<Hz; ++I)
            assert(Sprint.Sample(Dt,760.,0.,true,false,0.,0.,0.,{},760.,0.,0.,{1.,0.,0.})<=0.);
        assert(Sprint.Lean<.00001);
        for (int I=0; I<Hz; ++I) FeedSprint(760.,.75);
        const double Hold=Sprint.Lean;
        assert(Hold>.64 && Hold<.65);
        Sprint.Sample(0.,0.,0.,true,false,0.,0.,0.,{},0.,0.,0.,{.75,0.,0.});
        assert(Hold==Sprint.Lean);
        assert(Sprint.Sample(.51,760.,0.,true,false,1.,1.,1.,{},760.)==0.);
        assert(Sprint.Lean==0. && Sprint.Incline==0. && Sprint.DriveLoad==0.);
        FEyeMotion WalkOnly,RunOnly,SwayOnly,AccelOnly,Wet,Dry;
        double Stop=0.,WalkLift=0.,RunLift=0.,Foot=0.;
        for (int I=0; I<4*Hz; ++I)
        {
            const double Speed=I<Hz ? 430. : I<2*Hz ? 760. : 0.;
            const bool Left=(I*4/Hz)%2;
            const FGaitPose Pose{Left ? 91. : 95.,Left ? 9. : 24.,Left ? 24. : 9.};
            auto Feed=[&](FEyeMotion& Eye,double Walk,FStepContext Input) {
                return Eye.Sample(Dt,Speed,0.,true,false,Walk,0.,0.,Pose,Speed,0.,0.,Input);
            };
            const double A=Feed(WalkOnly,1.,{0.,0.,0.});
            const double B=Feed(RunOnly,0.,{1.,0.,0.});
            if (Speed==760.) { assert(A==0.); RunLift=std::max(RunLift,std::abs(B)); }
            if (Speed==430.) { assert(B==0.); WalkLift=std::max(WalkLift,std::abs(A)); }
            assert(Feed(SwayOnly,0.,{0.,1.,0.,0.,1.})==0.);
            Foot=std::max(Foot,std::abs(SwayOnly.Sway(1.)));
            assert(SwayOnly.DriftX==0. && SwayOnly.Nod(0.)==0.);
            assert(RunOnly.Sway(0.)==0. && WalkOnly.DriftX==0.);
            Feed(AccelOnly,0.,{0.,0.,1.});
            if (!Speed) Stop=std::max(Stop,AccelOnly.DriftX);
            Feed(Dry,1.,{1.,1.,1.,.28,0.,0.,false});
            Feed(Wet,1.,{1.,1.,1.,.28,0.,0.,true});
            if (I==Hz-1) assert(Wet.Ford>.99 && Wet.Grade>.27 && Wet.AirDemand>Dry.AirDemand);
        }
        assert(WalkLift>.6 && RunLift>.6 && Stop>2. && Foot>1.);
        assert(std::abs(AccelOnly.DriftX)<.001 && std::abs(Wet.Rock)<.001);
        assert(std::abs(SwayOnly.Balance)<.001 && std::abs(Wet.PitchBias)<.001);
        std::printf("%d Hz catch %.3f, walk %.3f, run %.3f, brake %.3f, sway %.3f cm\n",
                    Hz,Tenth,WalkLift,RunLift,Stop,Foot);
    }
    for (double Sign : {-1.,1.})
    {
        double Pitch=LimitOrbitPitch(75.*Sign,145.*Sign);
        assert(std::abs(75.*Sign+Pitch-89.9*Sign)<1.e-9);
        assert(LimitOrbitPitch(55.*Sign,Pitch)==Pitch);
        for (double Base : {-89.9,-80.,0.,35.,89.9})
        for (int I=0; I<=165; ++I)
        {
            Pitch=LimitOrbitPitch(Base,I*Sign);
            assert(std::abs(Base+Pitch)<=89.900001 && Pitch*Sign>=0. && std::abs(Pitch)<=I);
        }
    }
    // Turning from free look into V / a lens must not leave automatic
    // motion after the body or optics reach the eye. Sample independent
    // and diagonal turns, both signs, instant, variable frames and hitches.
    {
        int Cases=0;
        double Peak=0.;
        for (int Hz : {24,30,60,90,120,165,0,-1})
        for (double Rate : {0.,.1,10.,14.,80.})
        for (double Seconds : {0.,.1,.4,.5,1.})
        for (double StartYaw : {-178.,-90.,-5.,0.,37.8,135.,180.})
        for (double StartPitch : {-155.,0.,75.})
        for (bool Reverse : {false,true})
        {
            FBlend Eye, Lens;
            if (Reverse)
            {
                Eye.Advance(true,.12,.4,false);
                Eye.Advance(false,.04,.4,false);
            }
            const double Initial=std::hypot(StartYaw,StartPitch);
            double Yaw=StartYaw, Pitch=StartPitch, Time=0.;
            int I=0;
            while (Time<1.25 && Lens.Weight()<1.)
            {
                constexpr double Mixed[]={.007,.011,.026,.016,.009,.033};
                const double Dt=Hz>0 ? 1./Hz : Hz==0 ? Mixed[I%6] : I==3 ? .14 : .016;
                const double Prior=std::hypot(Yaw,Pitch), Before=Eye.Weight();
                const double Step=AlignToEye(Yaw,Pitch,Eye,Dt,Seconds,Rate,false);
                assert(Step>=0. && Step<=Dt);
                const double W=Eye.Advance(true,Step,Seconds,false);
                const double L=AdvanceOptics(Lens,Eye,true,Dt,Seconds,false);
                Time+=Dt;
                ++I;
                const double Arc=std::hypot(Yaw,Pitch);
                assert(Arc<=Prior+1.e-8 && Yaw*StartYaw>=0. && Pitch*StartPitch>=0.);
                assert(std::abs(Yaw*StartPitch-Pitch*StartYaw)<1.e-7);
                assert(W>=Before-1.e-8 && L<=W);
                if (W==1. || L==1.) assert(Arc==0.);
                if (Rate==0. || Seconds==0.) assert(Arc==0.);
                else
                {
                    const double Speed=(Prior-Arc)/Dt;
                    assert(Speed<=330.+1.e-6);
                    Peak=std::max(Peak,Speed);
                    // Check against an independent expression for the
                    // unbraked segment and the constant braking segment.
                    const double Braking=std::max(6.,Rate);
                    const double Knee=330./Braking;
                    const double Cruise=std::max(0.,(Initial-Knee)/330.);
                    const double Edge=std::min(Initial,Knee);
                    const double Brake=std::max(0.,std::sqrt(Edge)-
                        .5*std::sqrt(330.*Braking)*std::max(0.,Time-Cruise));
                    const double Expected=Time<Cruise ? Initial-330.*Time : Brake*Brake;
                    assert(std::abs(Arc-Expected)<1.e-6);
                    if (!Reverse && W==1.)
                    {
                        const double Total=std::max(Seconds,Cruise+2.*std::sqrt(Edge/(330.*Braking)));
                        assert(Time>=Total-1.e-6 && Time<=Total+Dt+1.e-6);
                    }
                }
            }
            assert(Yaw==0. && Pitch==0. && Eye.Weight()==1. && Lens.Weight()==1.);
            ++Cases;
        }
        FBlend Eye;
        double Yaw=178., Pitch=0.;
        assert(AlignToEye(Yaw,Pitch,Eye,0.,.4,14.,false)==0. && Yaw==178.);
        assert(AlignToEye(Yaw,Pitch,Eye,.01,.4,14.,true)==.01 && Yaw==0.);
        Yaw=178.;
        AlignToEye(Yaw,Pitch,Eye,.6,.4,14.,false);
        assert(Yaw==0.);
        std::printf("Orbit handoff %d cases, max %.3f deg/s, 088 residual at 400ms %.3f deg\n",
                    Cases,Peak,ReturnAngle(178.,.4));
    }
    for (double Reach : {0.,10.,14.,30.,32.})
    {
        double Last=0.;
        for (int Pitch=90; Pitch>=-90; --Pitch)
        {
            const double Pivot=ViewReach(Reach,Pitch,0.);
            assert(Pivot>=Last && Pivot<=Reach);
            if (Pitch>=-12) assert(Pivot==std::min(Reach,14.));
            if (Pitch<=-56) assert(Pivot==Reach);
            assert(ViewReach(Reach,Pitch,1.)==Reach);
            Last=Pivot;
        }
    }
    // Exercise each saved detent in isolation. With the other two
    // controls at zero, no other source may contribute to pitch or travel.
    for (int Hz : {30,60,90,120,165})
    {
        const double Dt=1./Hz;
        double LastWalk=-1., LastBreath=-1., LastLand=-1.;
        for (double Amount : {0.,.25,.5,.75,1.})
        {
            FEyeMotion Walk,Breathe,Land;
            double Weight=0., Air=0., Bend=0.;
            for (int I=0; I<4*Hz; ++I)
            {
                const double Phase=I*6.283185307179586*1.6/Hz;
                const FGaitPose Pose{92.+3.*std::cos(2.*Phase),12.+8.*std::sin(Phase),12.-8.*std::sin(Phase)};
                for (FEyeMotion* Eye : {&Walk,&Breathe,&Land})
                {
                    const bool Falling=I==3*Hz;
                    Eye->Sample(Dt,760.,Falling ? -700. : 0.,!Falling,Falling,
                        Eye==&Walk ? Amount : 0.,Eye==&Breathe ? Amount : 0.,
                        Eye==&Land ? Amount : 0.,Pose,760.,0.);
                }
                assert(Walk.Inhale==0. && Walk.Compression==0.);
                assert(Breathe.StepLift==0. && Breathe.Compression==0. && Breathe.DriftX==0.);
                assert(Land.Inhale==0. && Land.StepLift==0. && Land.DriftX==0.);
                Weight=std::max(Weight,std::abs(Walk.Sway(Amount)));
                Air=std::max(Air,std::abs(Breathe.Inhale));
                Bend=std::max(Bend,Land.Compression);
            }
            if (Amount==0.)
                assert(Weight==0. && Air==0. && Bend==0. && Walk.Nod(0.)==0.);
            assert(Weight>LastWalk && Air>LastBreath && Bend>LastLand);
            LastWalk=Weight;
            LastBreath=Air;
            LastLand=Bend;
            const double Effort=Breathe.Exertion;
            for (int I=0; I<Hz; ++I) Breathe.Sample(Dt,0.,0.,true,false,0.,Amount,0.);
            if (Amount>0.)
            {
                assert(Effort>.97 && Breathe.Exertion>.65 && Breathe.Exertion<.75);
                for (int I=0; I<15*Hz; ++I) Breathe.Sample(Dt,0.,0.,true,false,0.,Amount,0.);
                assert(Breathe.Exertion<.005);
            }
        }
        assert(LastWalk>2. && LastBreath>.65 && LastLand>5.4);
    }
    // A hard limit held the same direction for four successive frames
    // on the maximum-motion Windward landing. Keep a continuous response.
    {
        FEyeMotion Eye;
        Eye.Compression=5.;
        double Last=Eye.Nod(0.);
        for (int I=1; I<=120; ++I)
        {
            const double Nod=Eye.Nod(I/30.);
            assert(Nod<Last && Nod>-2.4);
            Last=Nod;
        }
        Eye.Compression=0.;
        Eye.StepLift=3.3;
        Last=Eye.Nod(0.);
        for (int I=1; I<=120; ++I)
        {
            const double Nod=Eye.Nod(-I/30.);
            assert(Nod>Last && Nod<1.25);
            Last=Nod;
        }
    }
    // Compare the peak change of vertical step against the former eye.
    // Cover partial touchdown frames, including a contact at either end.
    for (int Hz : {24,30,60,90,120,165})
    {
        const double Dt=1./Hz;
        double Ratio=0., Worst=0.;
        int Cases=0;
        for (double Rate : {10.,14.})
        for (double Strength : {.75,1.})
        for (double Speed : {230.,350.,430.,500.,550.,640.,700.,800.})
        for (int Time=0; Time<=100; ++Time)
        {
            const double Travel=-Speed*Dt*Time/100.;
            FEyeMotion Eye;
            Eye.Sample(Dt,0.,-Speed,false,true,0.,0.,Strength);
            double Delay=std::min(16.,Speed/Rate);
            double Prior=std::min(5.,Delay*.4), Last=Prior;
            double OldStep=-Speed*Dt, NewStep=OldStep, OldPeak=0., NewPeak=0.;
            for (int I=0; I<Hz; ++I)
            {
                const double Dz=I==0 ? Travel : 0.;
                Delay=Lag(Delay,Dz,Rate,Dt,16.);
                const double Height=std::clamp(.4*Delay,-5.,5.);
                const double Response=Eye.Sample(Dt,0.,0.,true,false,0.,0.,Strength,{},0.,0.,Dz);
                const double Relax=Eye.Touchdown(Height,Strength);
                assert(Relax>=0. && Relax<=Height && Eye.Touchdown(Height,0.)==0.);
                assert(Eye.Touchdown(-Height,Strength)==0.);
                // Do not spend the part of the step still in flight.
                if (I==0 && Time==100) assert(Relax<1.e-12 && std::abs(Response)<1.e-12);
                const double T=(I+1)*Dt/.065;
                const double Old=Height-1.6*Strength*std::min(1.,(Speed-200.)/480.)*T*std::exp(1.-T);
                const double Now=Height+Response-Relax;
                assert(Now>=-6. && Now<=Height);
                const double A=Dz+Old-Prior, B=Dz+Now-Last;
                OldPeak=std::max(OldPeak,std::abs(A-OldStep));
                NewPeak=std::max(NewPeak,std::abs(B-NewStep));
                OldStep=A;
                NewStep=B;
                Last=Now;
                Prior=Old;
            }
            assert(Eye.Touchdown(5.,Strength)==0.);
            const double R=NewPeak/OldPeak;
            Worst=std::max(Worst,R);
            Ratio+=R;
            ++Cases;
        }
        std::printf("%d Hz touchdown cases %d mean ratio %.5f worst %.6f\n",Hz,Cases,Ratio/Cases,Worst);
        assert(Ratio/Cases<.95 && Worst<1.);
    }
    // Replay the actual early contact and the downhill follow-through
    // from FG-Walk2. The eye must slow down through the next two steps.
    {
        FEyeMotion Eye;
        constexpr double Dt=1./60.;
        Eye.Sample(Dt,760.,-643.33,false,true,0.,0.,.75);
        double Last=784.43+69., PrevStep=-10.59;
        int I=0;
        double First=0.;
        for (const double Height : {783.75,782.45,781.15})
        {
            const double Motion=Eye.Sample(Dt,760.,0.,true,false,0.,0.,.75,{},0.,0.,I==0 ? -.68 : -1.30);
            // The fitted walk's measured lift above the eye includes gait.
            const double Up[]={5.,4.67,4.16};
            const double OldEye[]={68.40,67.42,66.55};
            const double OldTime=(I+1)*Dt/.065;
            const double PreviousDip=1.2*(643.33-200.)/480.*OldTime*std::exp(1.-OldTime);
            const double Now=Height+OldEye[I]+PreviousDip+Motion-Eye.Touchdown(Up[I],.75);
            const double Delta=Now-Last;
            if (I==0) First=Delta;
            assert(PrevStep<Delta && Delta<0. && Delta-PrevStep<7.5);
            PrevStep=Delta;
            Last=Now;
            ++I;
        }
        std::printf("60 Hz downhill replay first step %.3f cm, third %.3f cm\n",First,PrevStep);
    }
    // No free running wave. At steady velocity a frozen pose settles,
    // while alternating ankle support changes the sign of the lateral cue.
    for (int Hz : {24,30,60,90,120,165})
    {
        FEyeMotion Eye;
        const double Dt=1./Hz;
        auto Track=[&](FGaitPose Pose, double V){
            const double Z=Eye.Sample(Dt,std::abs(V),0.,true,false,.75,0.,0.,Pose,V,0.);
            assert(std::abs(Z)<=1.725 && std::abs(Eye.Side)<=1.451);
            assert(std::abs(Eye.DriftX)<=2.620 && Eye.DriftY==0.);
            return Z;
        };
        Track({},0.);
        double Start=0., Stop=0., High=0., Low=0.;
        for (int I=0; I<Hz*3; ++I)
        {
            const double A=I*6.283185307179586*1.5/Hz;
            const double Z=Track({92.+3.*std::cos(2.*A),12.+7.*std::sin(A),12.-7.*std::sin(A)},420.);
            Start=std::min(Start,Eye.DriftX);
            Low=std::min(Low,Z);
            High=std::max(High,Z);
        }
        assert(High>.7 && Low<-.7 && Start<-1.5 && std::abs(Eye.DriftX)<.001);
        for (int I=0; I<Hz; ++I) Track({92.,5.,23.},420.);
        assert(Eye.Side<-1.4);
        for (int I=0; I<Hz*2; ++I) Track({92.,23.,5.},420.);
        assert(Eye.Side>1.4 && std::abs(Eye.Lift)<.001);
        for (int I=0; I<Hz; ++I)
        {
            Track({},0.);
            Stop=std::max(Stop,Eye.DriftX);
        }
        assert(Stop>1.5 && std::abs(Eye.DriftX)<.002 && std::abs(Eye.Side)<.001);
        Track({92.,std::numeric_limits<double>::quiet_NaN(),5.},760.);
        assert(!Eye.HasPose);
        Eye.Sample(.75,760.,0.,true,false,1.,1.,1.);
        assert(Eye.DriftX==0. && Eye.Side==0. && !Eye.Primed);
        std::printf("%d Hz stride %.3f..%.3f cm, start %.3f stop %.3f cm\n",Hz,Low,High,Start,Stop);
    }
    {
        using Options = FreeGaze::FCameraOptions;
        constexpr Options Defaults;
        static_assert(Defaults.Valid() && Defaults.FollowRate()==22.f && Defaults.HeightRate()==14.f &&
            Defaults.RestoreRate()==12.f && Defaults.ReturnRate()==14.f);
        struct Range { int Options::*Field; int Lo, Hi; };
        const Range Fields[] = {
            {&Options::Shoulder,-55,55},{&Options::BlendMs,0,1000},{&Options::Response,0,2},
            {&Options::BobPercent,0,100},{&Options::SprintFov,0,4},{&Options::AnticipationCm,0,60},
            {&Options::EyeDegrees,65,110},{&Options::BreathPercent,0,100},{&Options::LandingPercent,0,100},
            {&Options::PivotCm,0,65},{&Options::Vertical,0,2},{&Options::Recovery,0,2},{&Options::Recenter,0,2},
            {&Options::RunPercent,0,100},{&Options::SwayPercent,0,100},
            {&Options::AccelPercent,0,100},{&Options::RotationPercent,0,100}
        };
        for (const auto& R : Fields)
        {
            Options Draft;
            for (int Value : {R.Lo-1,R.Lo,R.Hi,R.Hi+1,std::numeric_limits<int>::max(),std::numeric_limits<int>::min()})
            {
                Draft.*R.Field = Value;
                assert(Draft.Valid()==(Value==R.Lo || Value==R.Hi));
            }
        }
        Options Mixed;
        Mixed.Response=2;
        Mixed.Vertical=0;
        Mixed.Recovery=1;
        Mixed.Recenter=2;
        assert(Mixed.Valid() && Mixed.FollowRate()==16.f && Mixed.HeightRate()==0.f &&
               Mixed.RestoreRate()==12.f && Mixed.ReturnRate()==10.f);
        for (double Dt : {1./30.,1./60.,1./90.,1./120.,1./165.})
        {
            Mixed.Recenter=0;
            assert(ReturnAngle(40.,Dt,Mixed.ReturnRate())==0.);
            Mixed.Recenter=2;
            assert(ReturnAngle(12.,Dt,Mixed.ReturnRate())>ReturnAngle(12.,Dt,Defaults.ReturnRate()));
        }
    }
    for (double Gap : {.501,.75,1.5,2.})
    {
        assert(KeepLensAfterGap(Gap,0.,true,true));
        assert(KeepLensAfterGap(Gap,1.,true,true));
        assert(!KeepLensAfterGap(Gap,1.01,true,true));
        assert(!KeepLensAfterGap(Gap,0.,false,true));
        assert(!KeepLensAfterGap(Gap,0.,true,false));
        assert(!KeepLensAfterGap(Gap,std::numeric_limits<double>::quiet_NaN(),true,true));
    }
    assert(!KeepLensAfterGap(.5,0.,true,true));
    assert(!KeepLensAfterGap(std::numeric_limits<double>::infinity(),0.,true,true));
    // A mid-move reversal must move in the requested direction on the first
    // sample without instantly reflecting the previous peak speed. A second
    // reversal during that return must start at the actual displayed weight.
    for (int Hz : {24,30,60,90,120,165})
    {
        const double Dt=1./Hz;
        const auto Ease=[](double T){ return T*T*(3.-2.*T); };
        FBlend Travel;
        const double Middle=Travel.Advance(true,.2,.4,false);
        const double First=Travel.Advance(false,Dt,.4,false);
        const double OldTravel=Middle-Ease(.5-Dt/.4);
        assert(Middle==.5 && First<Middle && Middle-First<OldTravel*.4);
        std::printf("%d Hz midpoint reversal first step %.3f cm, old %.3f cm along the arm\n",
            Hz,(Middle-First)*355.,OldTravel*355.);
        for (double Duration : {.2,.3,.4,.5,.75,1.})
        {
            for (bool Toward : {true,false})
            {
                FBlend View;
                View.Advance(!Toward,0.,Duration,true);
                double Last=View.Weight();
                for (int I=0; I<Hz*4; ++I)
                {
                    const bool Next=(I%11)<6 ? Toward : !Toward;
                    const double Step=I%19==0 ? .071 : Dt;
                    assert(View.Advance(Next,0.,Duration,false)==Last);
                    const double Now=View.Advance(Next,Step,Duration,false);
                    assert(Now>=0. && Now<=1. && (Next ? Now>=Last : Now<=Last));
                    assert(std::abs(Now-Last)<=1.5*Step/Duration+1.e-6);
                    FBlend Split=View, Together=View;
                    const double Want=Together.Advance(!Next,.093,Duration,false);
                    for (double Part : {.01,.03,.013,.04}) Split.Advance(!Next,Part,Duration,false);
                    assert(std::abs(Want-Split.Weight())<1.e-8);
                    Last=Now;
                }
                for (int I=0; I<=Hz; ++I) View.Advance(Toward,Dt,Duration,false);
                assert(View.Weight()==(Toward ? 1. : 0.));
                View.Advance(!Toward,.05,Duration,false);
                View.Advance(Toward,.01,Duration,false);
                assert(View.Advance(!Toward,.001,Duration,true)==(Toward ? 0. : 1.));
                const double Normal=View.Advance(Toward,.1,Duration,false);
                assert(std::abs(Normal-(Toward ? Ease(.1/Duration) : Ease(1.-.1/Duration)))<1.e-9);
            }
        }
    }
    // Re-grip before the switch finishes, including changing player intent
    // while the lens is active. The photographic phase cannot lead the eye.
    {
        FBlend Eye, Instrument;
        double BeforeEye=0., BeforeLens=0.;
        unsigned State=823;
        auto Next=[&](){ State=1664525u*State+1013904223u; return State; };
        bool First=false, Held=false;
        for (int I=0; I<50000; ++I)
        {
            if (Next()%5u==0u) First=!First;
            if (Next()%7u==0u) Held=!Held;
            const double Dt=.006+.001*(Next()%55u);
            const double Time=.20+.05*(Next()%12u);
            const double Body=Eye.Advance(First || Held,Dt,Time,false);
            const double Optical=AdvanceOptics(Instrument,Eye,Held,Dt,Time,false);
            assert(Optical>=0. && Optical<=Body && Body<=1.);
            assert(Held ? Optical>=BeforeLens : Optical<=BeforeLens);
            assert(First || Held ? Body>=BeforeEye : Body<=BeforeEye);
            BeforeEye=Body;
            BeforeLens=Optical;
        }
        const FLensField Daylight{1.f,1.f}, Cool{5600.f,1.f}, Warm{4300.f,1.f};
        assert(FLensField::Mix(Cool,Warm,.5).Value==4950.f);
        const auto Partial=FLensField::Mix(Cool,{},.75);
        assert(Partial.Value==5600.f && Partial.Influence==.25f);
        const auto Changed=FLensField::Mix(Partial,Warm,.5);
        assert(Changed.Value==4560.f && Changed.Influence==.625f);
        assert(FLensField::Mix(Daylight,{},1.)==FLensField{});
        assert(FLensField::Mix({},Daylight,0.)==FLensField{});
        assert(FLensField::Mix(Changed,Cool,0.)==Changed);
    }
    // A fixed rig translates at a known velocity while the player changes
    // perspective. The next 100 ms must stop at the eye or third-person pose.
    for (int Hz : {24,30,60,90,120,165})
    {
        const double Dt=1./Hz;
        double LinearMiss=0., CorrectedMiss=0.;
        for (double Speed : {0.,430.,760.})
        {
            FBlend Walk;
            for (int Step=1; Step<=3*Hz; ++Step)
            {
                const bool TowardEye=Step<=Hz || (Step>2*Hz && Step%17<=8);
                const double Old=Walk.Weight();
                const double Now=Walk.Advance(TowardEye,Dt,.4,false);
                FBlend Preview=Walk, Replay=Walk;
                const double Future=Preview.Advance(TowardEye,.10,.4,false);
                for (int I=0; I<10; ++I) Replay.Advance(TowardEye,.01,.4,false);
                assert(std::abs(Replay.Weight()-Future)<1.e-8 && Walk.Weight()==Now);
                double Miss2=0.;
                for (int Axis=0; Axis<3; ++Axis)
                {
                    auto Path=[Axis](double Weight)
                    {
                        return Axis==0 ? -325.+355.*Weight : Axis==1 ?
                            22.*(1.-Weight)+ShoulderArc(Weight,22.) : 38.+26.*Weight+72.*Weight*(1.-Weight);
                    };
                    const double V=Axis==0 ? Speed : 0.;
                    const double Seen=Path(Now)-Path(Old)+V*Dt;
                    const double Estimate=ForecastShift(Seen,Path(Old),Path(Now),Path(Future),.10/Dt);
                    const double Truth=Path(Replay.Weight())-Path(Now)+V*.10;
                    CorrectedMiss=std::max(CorrectedMiss,std::abs(Estimate-Truth));
                    const double Error=Seen*.10/Dt-Truth;
                    Miss2+=Error*Error;
                }
                if (Speed==0. && Step<=Hz) LinearMiss=std::max(LinearMiss,std::sqrt(Miss2));
            }
        }
        assert(LinearMiss>60. && CorrectedMiss<1.e-6);
        std::printf("%d Hz fixed rig, linear peak %.2f cm, curve max component %.8f cm\n",
                    Hz,LinearMiss,CorrectedMiss);
    }
    // The upward arm flattens as the eye approaches. Predicting either
    // endpoint with the current bearing alone invents vertical motion.
    for (const int Hz : {24,30,60,90,120,165})
    {
        const double Limit=ArmPitch(75.,92.,325.), Dt=1./Hz;
        auto Z=[&](double W)
        {
            const double Angle=PitchAtWeight(Limit,W)*.017453292519943295;
            return (38.-325.*std::sin(Angle))*(1.-W)+64.*W+72.*W*(1.-W);
        };
        FBlend Rig;
        Rig.Phase=1.;
        for (int I=0; I<Hz*2; ++I)
        {
            const bool In=I>Hz/2 && (I%21)<=10;
            const double Before=Rig.Weight(), Now=Rig.Advance(In,Dt,.4,false);
            FBlend Pred=Rig, Replay=Rig;
            const double Preview=Pred.Advance(In,.1,.4,false);
            const double Change=ForecastShift(Z(Now)-Z(Before),Z(Before),Z(Now),Z(Preview),.1/Dt);
            for (int J=0; J<10; ++J) Replay.Advance(In,.01,.4,false);
            assert(std::abs(Z(Replay.Weight())-Z(Now)-Change)<1.e-6);
        }
        assert(PitchAtWeight(-80.,1.)==-80. && PitchAtWeight(Limit,.66)==0.);
    }
    // Analytic vertical wall at 45 cm, 12 cm probe, 1 cm ray margin.
    // A second ray at the compressed X clears this plane at full eye height.
    // A low overhead blocker must still reject that ray in the engine.
    double MinCompressed=100., MinCorrected=100.;
    for (int I=0; I<=100; ++I)
    {
        const double T=.01*I;
        const double Weight=EyeHeightWeight(T,0.);
        assert(Weight>=0. && Weight<=1. && Weight>=EyeHeightWeight(T-.01,0.));
        assert(EyeHeightWeight(T,1.)==0.);
        if (T<=.70) assert(Weight==0.);
        if (T>=.95) assert(Weight==1.);
    }
    for (double Height : {59.,64.,69.})
    {
        FClearance Arm;
        for (int I=0; I<=480; ++I)
        {
            const double Reach=54.-std::abs(I-240)*.1;
            const double Wanted=std::hypot(Reach,Height);
            const double Safe=Reach<=33. ? Wanted : Wanted*33./Reach-1.;
            const double Ratio=Arm.Solve(Wanted,Safe,1./120.,12.,I==0)/Wanted;
            const double X=Reach*Ratio, Z=Height*Ratio;
            const double Lifted=Z+(Height-Z)*EyeHeightWeight(1.,0.);
            assert(X<=33.+1.e-9 && X<=Reach+1.e-9 && std::abs(Lifted-Height)<1.e-9);
            if (Height==64.)
            {
                MinCompressed=std::min(MinCompressed,Z);
                MinCorrected=std::min(MinCorrected,Lifted);
            }
        }
    }
    assert(MinCompressed<39. && MinCorrected>=63.99);
    std::printf("45 cm wall at 64 cm eye height, minimum diagonal %.3f cm corrected %.3f cm\n",
                MinCompressed,MinCorrected);
    // A six-frame 60 Hz release and reversal predict the same inspection
    // and sprint weights as two 100 ms forecasts. Forecasts do not move V.
    double Lens=45., Speed=1.;
    for (int I=0; I<6; ++I)
    {
        Lens=Approach(Lens,90.,11.,1./60.);
        Speed=Approach(Speed,0.,8.,1./60.);
    }
    const double Release=Approach(45.,90.,11.,.1);
    assert(Release>75. && Release<75.1 && std::abs(Release-Lens)<1.e-9);
    assert(std::abs(Speed-Approach(1.,0.,8.,.1))<1.e-9);
    for (int I=0; I<6; ++I) Lens=Approach(Lens,45.,11.,1./60.);
    assert(std::abs(Lens-Approach(Release,45.,11.,.1))<1.e-9);
    FBlend Live;
    Live.Advance(true,.21,.4,false);
    FBlend Preview=Live;
    const double Predicted=Preview.Advance(false,.10,.4,false);
    assert(std::abs(Live.Phase-.525)<1.e-9);
    for (int I=0; I<5; ++I) Live.Advance(false,1./60.,.4,false);
    assert(std::abs(Live.Advance(false,1./60.,.4,false)-Predicted)<1.e-9);

    assert(CollarClearance(3.,12.,30.)==0.);
    assert(CollarClearance(30.,60.,30.)==24.);
    assert(CollarClearance(12.,24.,30.)>0.);
    assert(CollarClearance(std::numeric_limits<double>::quiet_NaN(),40.,30.)==0.);
    for (double Side : {0.,5.,22.,55.})
    {
        assert(ShoulderArc(0.,Side)==0. && ShoulderArc(1.,Side)==0.);
        double Old=0.;
        for (int I=1; I<=400; ++I)
        {
            const double T=I*.0025;
            const double W=T*T*(3.-2.*T);
            const double Bend=ShoulderArc(W,Side);
            assert(Bend==-ShoulderArc(W,-Side) && Bend>=0. && Bend<=58.01);
            assert(std::abs(Bend-Old)<1.);
            Old=Bend;
        }
    }
    for (const double Length : {150.,325.,600.})
        for (const double Room : {25., 76., 86., 110.})
        {
            double Previous=0.;
            for (int I=0; I<=900; ++I)
            {
                const double Degrees=I*.1;
                const double Pitch=ArmPitch(Degrees,Room,Length);
                assert(Pitch>=Previous && Pitch<=Degrees+1.e-8);
                assert(Pitch-Previous<=.100001);
                assert(Length*std::sin(Pitch/57.29577951308232)<=Room+1.e-6);
                assert(ArmPitch(-Degrees,Room,Length)==-Degrees);
                Previous=Pitch;
            }
        }
    for (const int Hz : {30,60,90,120,165,0})
    {
        const double Variable[] = {.003,.012,.027,.085,.008,.006,.024,.009,.014};
        int N=0;
        auto Step = [&]() { return Hz ? 1./Hz : Variable[N++%9]; };
        FShoulderMotion Shoulder;
        double Time=0.;
        while (Time<2.)
        {
            const double Dt=std::min(Step(),2.-Time);
            const double Before=Shoulder.Room;
            Shoulder.Advance(150.*Dt,760.,Dt,22.,false);
            Time+=Dt;
            assert(Shoulder.Room>=Before && Shoulder.Room<=1.);
            assert(Shoulder.Sway(325.)>=0. && Shoulder.Sway(325.)<18.86);
        }
        assert(Shoulder.Sway(325.)>16. && Shoulder.Pullback(325.)>34.);
        const double SprintRoom=Shoulder.Pullback(325.);
        Shoulder.Advance(-152.,760.,Step(),22.,false);
        assert(Shoulder.Sway(325.)==0. && Shoulder.Pullback(325.)>=SprintRoom);
        Time=0.;
        auto Ahead=Shoulder;
        Ahead.Advance(-12.,0.,.1,22.,false);
        while (Time<.1)
        {
            const double Dt=std::min(Step(),.1-Time);
            Shoulder.Advance(-120.*Dt,0.,Dt,22.,false);
            Time+=Dt;
        }
        assert(std::abs(Shoulder.Sway(325.)-Ahead.Sway(325.))<1.e-8);
        assert(std::abs(Shoulder.Pullback(325.)-Ahead.Pullback(325.))<1.e-8);
        assert(Shoulder.Sway(325.)<-4. && Shoulder.Pullback(325.)>25.);
        while (Time<1.5)
        {
            const double Dt=std::min(Step(),1.5-Time);
            Shoulder.Advance(0.,0.,Dt,22.,false);
            Time+=Dt;
        }
        assert(Shoulder.Pullback(325.)<.06 && std::abs(Shoulder.Sway(325.))<.001);
        Shoulder.Advance(10.,760.,.1,0.,false);
        assert(Shoulder.Sway(325.)==0. && Shoulder.Pullback(325.)==0.);
        std::printf("%d Hz sprint %.3f cm, after 100 ms %.3f, side %.3f cm\n",Hz,
                    SprintRoom,Ahead.Pullback(325.),Ahead.Sway(325.));
        double X=0., Z=0., T=0.;
        while (T<2.)
        {
            const double Dt=std::min(Step(),2.-T);
            X=Lag(X,760.*Dt,22.,Dt,38.);
            Z=Lag(Z,180.*Dt,14.,Dt,16.);
            assert(X<=0. && X>=-38. && Z<=0. && Z>=-16.);
            T+=Dt;
        }
        assert(std::abs(X+760./22.)<1e-6 && std::abs(Z+180./14.)<1e-6);
        const double Peak=X;
        double Rest=0.;
        while (X<-.5)
        {
            const double Dt=Step(), Prev=X;
            X=Lag(X,0.,22.,Dt,38.);
            assert(Prev<=X && X<=0.);
            Rest+=Dt;
            assert(Rest<.3);
        }
        X=Lag(Peak,-760.*.12,22.,.12,38.);
        assert(X>0. && X<38.);
        FEyeMotion Eye;
        double Return=180., Clock=0., Dip=0.;
        for (int I=0; I<20; ++I)
            assert(Eye.Sample(.01,0.,-800.,false,true,0.,0.,1.)==0.);
        while (Clock<1.)
        {
            const double Dt=std::min(Step(),1.-Clock);
            Clock+=Dt;
            const double Before=Return;
            Return=ReturnAngle(Return,Dt);
            assert(Return>=0. && Return<=Before && Before-Return<=330.*Dt+1.e-8);
            assert(ReturnAngle(-Before,Dt)==-Return);
            const double Motion=Eye.Sample(Dt,0.,0.,true,false,0.,0.,1.);
            assert(Motion>=-6. && Motion<=0.);
            if (Clock>.8) assert(Motion==0.);
            Dip=std::min(Dip,Motion);
        }
        assert(Dip<-4.4 && Return<.02);
        assert(std::abs(Return-ReturnAngle(ReturnAngle(180.,.5),.5))<1.e-8);
        Eye={};
        Clock=0.;
        double MaxBreath=0., PriorAir=0., PeakTime=0., Lowest=0.;
        while (Clock<4.4)
        {
            const double Dt=std::min(Step(),4.4-Clock);
            Clock+=Dt;
            const double B=Eye.Sample(Dt,0.,-140.,true,false,0.,1.,1.);
            // One smooth chest excursion per resting breath. Asymmetric
            // timing, no cusp at either end and no second peak.
            assert(std::abs(B)<=1.120001 && std::abs(B-PriorAir)<=2.02*Dt+1.e-8);
            if (Clock<.836 || Clock-Dt>3.564) assert(B>=PriorAir-1.e-8);
            if (Clock-Dt>.836 && Clock<3.564) assert(B<=PriorAir+1.e-8);
            Lowest=std::min(Lowest,B);
            if (B>MaxBreath) PeakTime=Clock;
            PriorAir=B;
            assert(std::abs(Eye.Nod(0.)-.295*B)<1.e-9);
            MaxBreath=std::max(MaxBreath,B);
        }
        assert(MaxBreath>1.10 && Lowest<-1.10 && std::abs(PeakTime-.836)<.13 && std::abs(PriorAir)<1.e-8);
        for (int I=0; I<400; ++I)
            assert(std::abs(Eye.Sample(Step(),760.,0.,true,false,1.,1.,1.))<=.8);
        assert(Eye.Sample(.02,760.,0.,true,false,0.,0.,0.)==0.);
        assert(Eye.Sample(1.,760.,0.,true,false,1.,1.,1.)==0.);
        assert(Eye.Sample(.02,760.,0.,true,false,1.,std::numeric_limits<double>::quiet_NaN(),1.)==0.);
        FBlend View;
        T=0.;
        double PrevBlend=0.;
        while (T<.4)
        {
            double Dt=std::min(Step(),.4-T);
            T+=Dt;
            double AlphaNow=View.Advance(true,Dt,.4,false);
            assert(AlphaNow>=PrevBlend && AlphaNow<=1.);
            PrevBlend=AlphaNow;
        }
        assert(PrevBlend==1.);
        for (int I=0; I<100; ++I)
        {
            double Up=View.Advance(false,.12,.4,false);
            assert(Up>0. && Up<1. && View.Advance(true,0.,.4,false)==Up);
            assert(View.Advance(true,.12,.4,false)==1.);
        }
        assert(View.Advance(false,.01,0.,false)==0.);
        assert(View.Advance(true,.01,.5,true)==1.);
        assert(View.Advance(false,1.,.5,false)==0.);
        FClearance Arm;
        assert(Arm.Solve(325.,325.,.01,12.,true)==325.);
        assert(Arm.Solve(325.,125.,.01,12.,false)==125.);
        for (int I=0; I<15; ++I)
        {
            assert(Arm.Solve(325.,325.,.02,12.,false)<=125.);
            assert(Arm.Solve(325.,124.-I,.01,12.,false)==124.-I);
        }
        T=0.;
        while (Arm.Limited)
        {
            const double Dt=Step(), Prev=Arm.Length;
            Arm.Solve(325.,325.,Dt,12.,false);
            assert(Arm.Length>=Prev && Arm.Length<=325.);
            T+=Dt;
            assert(T<.8);
        }
        std::printf("%d Hz landing %.4f cm idle %.4f cm recenter %.5f deg at 1s\n",Hz,Dip,MaxBreath,Return);
        std::printf("%d Hz sprint %.3f cm slope %.3f cm stop<0.5 %.4fs clear<0.1 %.4fs\n",Hz,Peak,Z,Rest,T);
    }
    assert(Lag(3.,1.,0.,.03,38.)==0.);
    assert(Lag(3.,1.,22.,0.,38.)==0.);
    assert(Lag(3.,1.,22.,2.,38.)==0.);
    assert(Lag(3.,1.,22.,std::numeric_limits<double>::quiet_NaN(),38.)==0.);
    assert(Lag(3.,2000.,22.,.02,38.)==-38.);
    std::puts("GAZE_MOTION PASS");
}
