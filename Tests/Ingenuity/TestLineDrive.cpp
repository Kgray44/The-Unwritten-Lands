#include "LineDrive.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <vector>

using namespace Ingenuity::LineV1;
constexpr double G=9.80665,Step120=MaxStepS;
constexpr Profile TestMotor{.05,110.,60.,1500.,.8,3200.,450.,2.4,1.,.1};
constexpr Key Site{98,65,3,2,7};
constexpr Point Down{0.,0.,-G};
#define CHECK(X) do { if (!(X)) {std::fprintf(stderr,"drive %d failed: %s\n",__LINE__,#X);std::exit(1);} }while(false)
static Acceptance Accept(const Proposal& P) {return {P.Tag,P.Ticket,P.A,P.B,P.InputJ};}

struct Pair
{
    Line Cord;
    Drive Drum;
    Body A{},B{};
    double Budget=50000.,Elapsed=0.,PeakN=0.,Extension=0.;
    int Count=0;
    Pair(Point DeltaM={0.,0.,-4.},double Paid=4.,double Mass=80.,Profile P=TestMotor,double Capacity=30.)
    {
        A.Mount={1,1,1,{},{}};
        A.Motion=Mobility::Fixed;
        B.Mount={2,2,1,{},DeltaM*100.};
        B.Motion=Mobility::Free;
        B.InverseKg=1./Mass;
        B.AccelerationMs2=Down;
        Sample S{{Site,1,1},A.Mount,B.Mount,Paid};
        CHECK(Cord.Create(S,Capacity).Ok);
        ++S.Tag.Step;
        ++S.Tag.Route;
        ++S.B.Component;
        ++B.Mount.Component;
        CHECK(Cord.Latch(S).Ok && Drum.Attach(Cord,P).Ok);
    }
    Frame Next(Command Intent=Command::Brake,double Time=Step120) const
    {
        auto Tag=Cord.Read().Current.Tag;
        ++Tag.Step;
        return {Tag,A,B,Time,Budget,Intent,true};
    }
    static void Apply(Body& Part,Reaction R,double Time)
    {
        Part.VelocityMs=Part.VelocityMs+Part.AccelerationMs2*Time+R.ImpulseNs*Part.InverseKg;
        Part.OmegaRadS=Part.OmegaRadS+Part.SpinChange(R.MomentNms);
        Part.Mount.WorldCm=Part.Mount.WorldCm+R.TravelM*100.;
        Part.OffsetM=R.OffsetAfterM;
    }
    Proposal Run(Command Intent=Command::Brake,double Time=Step120)
    {
        const auto P=Drum.Propose(Cord,Next(Intent,Time));
        if (!P.Ticket || P.EndsLine()) std::fprintf(stderr,"At %.9f s: %s\n",Elapsed,P.Why);
        CHECK(P.Ticket && !P.EndsLine() && P.Seconds>0. && P.Seconds<=Time);
        CHECK(P.TensionN>=0. && P.TensionN<=TestMotor.BrakeN && P.HeatJ>=0.);
        CHECK(P.InputJ<=TestMotor.PowerW*Time+1.e-8 && std::abs(P.InputJ-P.HeatJ-P.BodyJ)<1.e-8);
        CHECK((P.A.ImpulseNs+P.B.ImpulseNs).Size()<1.e-10);
        CHECK(Drum.Commit(Cord,Accept(P)).Ok);
        Budget-=P.InputJ;
        Apply(A,P.A,P.Seconds);
        Apply(B,P.B,P.Seconds);
        Elapsed+=P.Seconds;
        ++Count;
        PeakN=std::max(PeakN,P.TensionN);
        Extension=std::max(Extension,Cord.Read().RoutedM-Cord.Read().Current.PaidM);
        CHECK(Extension<1.e-8 && Cord.Read().SlackM>=0. && std::abs(Drum.Read().BalanceJ())<1.e-6);
        return P;
    }
    void FrameTime(Command Intent,double Time)
    {
        const int N=Steps(Time);
        CHECK(N>0);
        for (int I=0;I<N;++I)
        {
            double Left=Time/N;
            int Splits=0;
            while (Left>=1.e-6)
            {
                CHECK(++Splits<=5);
                const auto P=Run(Intent,Left);
                Left-=P.Seconds;
            }
        }
    }
    double Energy() const
    {
        return (.5*B.VelocityMs.Dot(B.VelocityMs)+G*B.Mount.WorldCm.Z*.01)/B.InverseKg;
    }
};

static void Safety()
{
    Pair P;
    Drive Duplicate;
    CHECK(!Duplicate.Attach(P.Cord,TestMotor).Ok);
    CHECK(Steps(.2)==24 && Steps(.201)==0 && !Steps(0.) && !Steps(std::numeric_limits<double>::infinity()));
    auto Invalid=P.Next();
    Invalid.B.Motion=Mobility::Missing;
    CHECK(!P.Drum.Propose(P.Cord,Invalid).Ticket);
    Invalid=P.Next();
    ++Invalid.B.Mount.Generation;
    CHECK(!P.Drum.Propose(P.Cord,Invalid).Ticket);
    Invalid=P.Next();
    Invalid.A.VelocityMs.X=std::numeric_limits<double>::quiet_NaN();
    CHECK(!P.Drum.Propose(P.Cord,Invalid).Ticket);
    const auto Before=P.Cord.Read();
    auto F=P.Next(Command::Wind);
    const auto Offered=P.Drum.Propose(P.Cord,F);
    CHECK(Offered.Ticket && Offered.InputJ>0. && !P.Drum.Propose(P.Cord,F).Ticket);
    auto Short=Accept(Offered);
    Short.B.TravelM={};
    CHECK(!P.Drum.Commit(P.Cord,Short).Ok && P.Cord.Read()==Before && !P.Drum.Read().InputJ);
    CHECK(P.Drum.Cancel(F.Tag,Offered.Ticket).Ok);
    F.B.Motion=Mobility::Blocked;
    F.B.AccelerationMs2={};
    F.B.InverseKg=0.;
    const auto Stop=P.Drum.Propose(P.Cord,F);
    CHECK(Stop.Ticket && Stop.Status==Response::Stalled && !Stop.InputJ && Stop.B.TravelM==Point{});
    CHECK(!P.Drum.Commit(P.Cord,Accept(Offered)).Ok && P.Drum.Commit(P.Cord,Accept(Stop)).Ok);
    CHECK(!P.Drum.Commit(P.Cord,Accept(Stop)).Ok && !P.Drum.Propose(P.Cord,F).Ticket);
    CHECK(P.Cord.Read().Current.PaidM==4.);
    auto Old=P.Cord.Read().Current.Tag;
    --Old.Route;
    CHECK(!P.Cord.Release(Old).Ok);
    auto New=P.Next(Command::Wind);
    const auto Active=P.Drum.Propose(P.Cord,New);
    CHECK(Active.InputJ>0. && P.Drum.Release(P.Cord,New.Tag).Ok);
    CHECK(!P.Drum.Commit(P.Cord,Accept(Active)).Ok && !P.Cord.Read().Live() && !P.Drum.Read().InputJ);
    Pair Gone;
    const auto Draft=Gone.Drum.Propose(Gone.Cord,Gone.Next(Command::Wind));
    CHECK(Gone.Cord.Destroy(Site).Ok && !Gone.Drum.Commit(Gone.Cord,Accept(Draft)).Ok);
    Pair Wall;
    auto Hit=Wall.Next(Command::Wind);
    Hit.PathClear=false;
    const auto Lost=Wall.Drum.Propose(Wall.Cord,Hit);
    CHECK(Lost.Status==Response::Obstructed && Wall.Drum.Commit(Wall.Cord,Accept(Lost)).Ok && !Wall.Cord.Read().Live());
    Pair Empty;
    Empty.Budget=0.;
    CHECK(Empty.Run(Command::Wind).Status==Response::Stalled && !Empty.Drum.Read().InputJ);
    Pair Heavy({0.,0.,-4.},4.,200.);
    CHECK(Heavy.Run(Command::Wind).Status==Response::Stalled && !Heavy.Drum.Read().InputJ);
    Pair Excess({0.,0.,-4.},4.,400.);
    const auto Slip=Excess.Drum.Propose(Excess.Cord,Excess.Next());
    CHECK(Slip.Status==Response::Overload && Excess.Drum.Commit(Excess.Cord,Accept(Slip)).Ok &&
        !Excess.Cord.Read().Live() && Slip.B.ImpulseNs==Point{});
    Pair Coincident({},.5);
    CHECK(Coincident.Run().Status==Response::Slack);
    Pair Approaching;
    Approaching.B.VelocityMs.Z=2.;
    CHECK(!Approaching.Run().TensionN && Approaching.Cord.Read().SlackM>0.);
    Pair Catch({0.,0.,-3.99});
    Catch.B.VelocityMs.Z=-2.;
    const auto Free=Catch.Run();
    CHECK(Free.Seconds<Step120 && Free.B.ImpulseNs==Point{} && !Free.InputJ);
    const auto Held=Catch.Run(Command::Brake,Step120-Free.Seconds);
    CHECK(Held.ImpactJ>150. && Held.B.CatchNs.Size()<TestMotor.CatchLimitNs &&
          Catch.B.VelocityMs.Size()<1.e-6 && !Held.InputJ);
    // Both boundaries would be slack. The apex crosses the taut radius.
    Pair Skim({0.,0.,3.99995});
    Skim.B.VelocityMs.Z=.04;
    auto Touch=Skim.Run();
    CHECK(Touch.Seconds<Step120*.5 && Touch.B.ImpulseNs==Point{});
    const auto Turn=Skim.Run(Command::Brake,Step120-Touch.Seconds);
    CHECK(Turn.B.CatchNs.Z<0. && Turn.ImpactJ>0.);
    Pair Shock;
    Shock.B.VelocityMs.Z=-10.;
    CHECK(Shock.Drum.Propose(Shock.Cord,Shock.Next()).Status==Response::Overload);
}

// Enter a known power limit without imposing a drum rate or altering a
// receipt. The moving mass and the reel first accelerate together. At
// 1.24 m/s the new load requires 1520 W at constant speed (limit 1500 W).
static void LoadedSlowdown()
{
    Pair P({0.,0.,-4.},4.,100.);
    P.B.AccelerationMs2={};
    for (int I=0;I<62;++I) CHECK(P.Run(Command::Wind).Seconds==Step120);
    const double Start=P.Drum.Read().RateRadS*TestMotor.RadiusM;
    CHECK(std::abs(Start-1.24)<1.e-9 && std::abs(P.B.VelocityMs.Z-Start)<1.e-8);
    CHECK(P.Cord.Read().SlackM<=1.e-9);
    P.B.AccelerationMs2=Down;
    const double Before=P.Energy();
    const auto Pull=P.Run(Command::Wind);
    CHECK(Pull.Status==Response::Winding && Pull.Seconds==Step120);
    CHECK(Pull.RateMs<Start && std::abs(Pull.RateMs-1.238957)<1.e-6);
    CHECK(Pull.TensionN>968. && Pull.TensionN<969. && Pull.B.CatchNs==Point{});
    CHECK(Pull.InputJ>12.49 && Pull.InputJ<=TestMotor.PowerW*Step120);
    CHECK(std::abs(P.Energy()-Before-Pull.BodyJ)<1.e-7 && P.Cord.Read().SlackM<=1.e-9);
    P.FrameTime(Command::Wind,1./24.);
    // A real approach faster than the winding limit must still go free.
    P.B.VelocityMs.Z=4.;
    const auto Free=P.Run(Command::Wind);
    CHECK(Free.Seconds==Step120 && Free.B.ImpulseNs==Point{} && P.Cord.Read().SlackM>.01);

    // The last 0.317 mm forces the entry rate below the previous rate.
    // The matched opening speed must never override the remaining stroke.
    for (bool Wind:{true,false})
    {
        const double Initial=Wind ? TestMotor.MinimumM+.0024 : 4.;
        const double Limit=Wind ? TestMotor.MinimumM : Initial+.0024;
        const Command Mode=Wind ? Command::Wind : Command::PayOut;
        Pair End({0.,0.,-Initial},Initial,100.,TestMotor,Wind ? 4. : Limit);
        for (int I=0;I<5;++I) End.Run(Mode);
        CHECK(std::abs(End.Drum.Read().RateRadS*TestMotor.RadiusM-(Wind ? .1 : -.1))<1.e-8);
        const auto Last=End.Run(Mode);
        CHECK(std::abs(Last.PaidM-Limit)<1.e-10 && Last.RateMs==0.);
        CHECK(End.Run(Mode).Status==Response::EndStop);
    }
}

static void Offset()
{
    for (double Sign:{-1.,1.})
    {
        Pair P({2.,0.,0.},2.,2.);
        P.A.Motion=Mobility::Free;
        P.A.InverseKg=.25;
        P.A.VelocityMs={-1.,0.,0.};
        P.B.AccelerationMs2={};
        P.B.VelocityMs={1.,0.,0.};
        P.B.OffsetM={0.,.4*Sign,0.};
        P.B.InvPrincipal={1.,2.,3.};
        P.B.OmegaRadS={0.,0.,-.25*Sign};
        CHECK(std::abs(P.B.AtPoint().X-1.1)<1.e-12);
        const auto R=P.Run();
        CHECK(R.B.MomentNms.Z*Sign>0. && R.A.ImpulseNs.X>0.);
        CHECK((P.A.VelocityMs*4.+P.B.VelocityMs*2.-Point{-2.,0.,0.}).Size()<1.e-9);
        CHECK(std::abs(R.A.CatchNs.X-2.1/(.75+.4*.4*3.))<1.e-9);
        Point Centroid={2.,-.4*Sign,0.};
        Point StartVelocity={1.,0.,0.};
        for (int I=0;I<120;++I)
        {
            const auto Step=I ? P.Run() : R;
            Centroid=Centroid+(StartVelocity+(Step.B.ImpulseNs+Step.B.CatchNs)*.25)*Step.Seconds;
            StartVelocity=P.B.VelocityMs;
            const Point Actual=Centroid+P.B.OffsetM;
            CHECK((Actual-P.B.Mount.WorldCm*.01).Size()<1.e-8);
            CHECK(std::abs(P.B.OffsetM.Size()-.4)<1.e-8);
            CHECK((P.A.VelocityMs*4.+P.B.VelocityMs*2.-Point{-2.,0.,0.}).Size()<1.e-8);
        }
        const double Final=2.*P.A.VelocityMs.Dot(P.A.VelocityMs)+P.B.VelocityMs.Dot(P.B.VelocityMs)
            +P.B.OmegaRadS.Z*P.B.OmegaRadS.Z/6.;
        CHECK(std::abs(3.+.25*.25/6.-Final-P.Drum.Read().HeatJ)<1.e-6);
        std::printf("Offset %+.1f m moment %+.6f Nms, linear momentum error %.3g Ns\n",
            .4*Sign,R.B.MomentNms.Z,std::abs(4.*P.A.VelocityMs.X+2.*P.B.VelocityMs.X+2.));
    }
}
static void Swing(double Length)
{
    constexpr double Start=.05;
    Pair P({Length*std::sin(Start),0.,-Length*std::cos(Start)},Length);
    const auto Initial=P.Energy();
    double Last=0.,MaxGain=0.;
    int Crossings=0;
    const double Period=2.*std::numbers::pi*std::sqrt(Length/G);
    for (int I=0;I<4000 && Crossings<5;++I)
    {
        const auto X=P.B.Mount.WorldCm.X;
        const auto T=P.Elapsed;
        P.Run();
        MaxGain=std::max(MaxGain,P.Energy()-Initial);
        if (X>0. && P.B.Mount.WorldCm.X<=0.)
        {
            const double Hit=T+(P.Elapsed-T)*X/(X-P.B.Mount.WorldCm.X);
            if (Crossings) CHECK(std::abs((Hit-Last)/Period-1.)<.003);
            if (Crossings==4)
                std::printf("Swing %.1f m: %.6f vs %.6f s, gain %.3g J\n",Length,Hit-Last,Period,MaxGain);
            Last=Hit;
            ++Crossings;
        }
    }
    CHECK(Crossings==5 && MaxGain<1.e-4 && !P.Drum.Read().InputJ);
    const auto Exit=P.B.VelocityMs;
    CHECK(std::abs(Exit.X)>.1 && P.Drum.Release(P.Cord,P.Cord.Read().Current.Tag).Ok);
    CHECK(P.B.VelocityMs==Exit && !P.Drum.Propose(P.Cord,P.Next()).Ticket);
}

static double Cycle(int Pattern)
{
    Pair P({0.,0.,-4.},4.,80.,TestMotor,4.);
    const double Initial=P.Energy();
    double MaxError=0.,Drift=0.;
    for (int I=0;I<240;++I)
    {
        const auto Hold=P.Run();
        if (std::abs(Hold.TensionN-80.*G)>=1.e-5 || Hold.HeatJ)
            std::fprintf(stderr,"hold step %d force %.14g heat %.14g drift %.14g v %.14g\n",I,Hold.TensionN,Hold.HeatJ,Drift,P.B.VelocityMs.Z);
        CHECK(std::abs(Hold.TensionN-80.*G)<1.e-5 && !Hold.InputJ && !Hold.HeatJ);
        Drift=std::max(Drift,std::abs(P.Cord.Read().RoutedM-4.));
    }
    CHECK(Drift<1.e-8);
    Ingenuity::Flex::Span<12> Local;
    auto PhaseFor=[&](Command Intent,int Steps120)
    {
        int I=0;
        while (Steps120)
        {
            constexpr int Mix[]={1,4,2,3,24,2,1};
            const int Count=std::min(Steps120,Pattern ? 120/Pattern : Mix[I++%7]);
            P.FrameTime(Intent,Step120*Count);
            const auto& L=P.Drum.Read();
            MaxError=std::max(MaxError,std::abs(P.Energy()-Initial-L.BodyJ));
            if (Pattern==60 && Intent==Command::Wind)
            {
                const auto Held=P.Cord.Read();
                bool Dirty=false;
                CHECK(Shape(Local,Held,{},Count*Step120,Dirty).Ok && P.Cord.Read()==Held);
            }
            Steps120-=Count;
        }
    };
    PhaseFor(Command::Wind,120);
    const double Lift=4.-P.Cord.Read().RoutedM;
    CHECK(Lift>.6 && P.Drum.Read().RateRadS>0. && P.Drum.Read().RateRadS<60.);
    CHECK(std::abs(P.Drum.Read().PhaseRad-Lift/TestMotor.RadiusM)<1.e-6);
    PhaseFor(Command::Brake,144);
    const double Held=P.Cord.Read().RoutedM;
    CHECK(std::abs(Held-(4.-Lift))<1.e-6 && P.B.VelocityMs.Size()<1.e-6);
    PhaseFor(Command::PayOut,300);
    PhaseFor(Command::Brake,60);
    const auto& L=P.Drum.Read();
    std::printf("Hz %d lift %.8f m, peak %.3f N, static drift %.3g m, extension %.3g m, debit %.7f heat %.7f J, max physical error %.3g J\n",
        Pattern,Lift,P.PeakN,Drift,P.Extension,L.InputJ,L.HeatJ,MaxError);
    CHECK(std::abs(P.Cord.Read().RoutedM-4.)<1.e-7 && std::abs(L.PhaseRad)<1.e-6);
    CHECK(std::abs(L.InputJ-L.HeatJ)<.001 && MaxError<.001);
    return Lift;
}

static void Handheld()
{
    // Same surface force, power and speed as the 50 mm rig, at the
    // 28 mm fairlead pitch used in the device owner's visible drum.
    Profile Hand=TestMotor;
    Hand.RadiusM=.028;
    Hand.FreeRadS=TestMotor.FreeRadS*TestMotor.RadiusM/Hand.RadiusM;
    Hand.StallNm=TestMotor.StallNm*Hand.RadiusM/TestMotor.RadiusM;
    Pair Small({0.,0.,-4.},4.,80.,Hand),Large;
    for (int I=0;I<144;++I)
    {
        const auto A=Small.Run(Command::Wind),B=Large.Run(Command::Wind);
        CHECK(std::abs(A.PaidM-B.PaidM)<1.e-5 && std::abs(A.InputJ-B.InputJ)<.001);
        CHECK(A.ShaftNm<=Hand.StallNm && B.ShaftNm<=TestMotor.StallNm);
    }
    const auto& Out=Small.Drum.Read();
    CHECK(std::abs(Out.PhaseRad*.028-Large.Drum.Read().PhaseRad*.05)<1.e-5);
    std::printf("Handheld %.3f Nm %.6f rad/s free, winding %.6f rad, %.6f J from fixture\n",
        Hand.StallNm,Hand.FreeRadS,Out.PhaseRad,Out.InputJ);
}

#ifndef UNWRITTEN_FUNCTIONAL_ONLY
static void Cost()
{
    using Clock=std::chrono::steady_clock;
    std::vector<double> Timings;
    Timings.reserve(200);
    // Batch loaded and constrained paths separately, including setup.
    double Sum=0.;
    for (int Mode=0;Mode<3;++Mode)
    {
    Timings.clear();
    for (int I=0;I<210;++I)
    {
        Pair Loaded({0.,0.,-25.},25.);
        if (!Mode) for(int K=0;K<120;++K) Loaded.Run(Command::Wind);
        const auto Start=Clock::now();
        for (int J=0;J<64;++J)
        {
            if (!Mode)
            {
                for (int K=0;K<8;++K) Sum+=Loaded.Run(Command::Wind).TensionN;
                continue;
            }
            Pair P({0.,0.,Mode==2 ? -3.99 : -4.},4.,Mode==1 ? 200. : 80.);
            if (Mode==2) P.B.VelocityMs.Z=-2.;
            for (int K=0;K<8;++K)
                Sum+=P.Run(Mode==2 ? Command::Brake : Command::Wind).TensionN;
        }
        const auto End=Clock::now();
        if (I>=10) Timings.push_back(std::chrono::duration<double,std::micro>(End-Start).count()/512.);
    }
    std::sort(Timings.begin(),Timings.end());
    std::printf("%s, 200 batches of 512 steps, median %.3f p95 %.3f p99 %.3f max %.3f us/step, check %.0f\n",
        Mode==0 ? "Steady wind" : Mode==1 ? "Stall" : "Take-up",
        Timings[99],Timings[189],Timings[197],Timings.back(),Sum);
    }
}
#endif

int main()
{
    Safety();
    LoadedSlowdown();
    Offset();
    Swing(2.);
    Swing(6.);
    const auto Ref=Cycle(120);
    for (int Hz:{30,60,0}) CHECK(std::abs(Cycle(Hz)-Ref)<1.e-5);
    Pair Light({0.,0.,-4.},4.,20.);
    Pair Heavy;
    for (int I=0;I<160;++I) {Light.Run(Command::Wind);Heavy.Run(Command::Wind);}
    CHECK(Light.Drum.Read().RateRadS>Heavy.Drum.Read().RateRadS);
    std::printf("Loaded speeds %.6f vs %.6f m/s\n",Light.Drum.Read().RateRadS*.05,Heavy.Drum.Read().RateRadS*.05);
    Handheld();
#ifndef UNWRITTEN_FUNCTIONAL_ONLY
    Cost();
#endif
    std::puts("PASS direct winch, receipts, grip loss, brake, slack, load and work bounds");
}
