// Standalone C++20, include Source/UnwrittenLands/Equipment. The logged
// contact coordinates are rounded to .001 cm. Replay the actual transfer,
// assembly and drive. This collision-free receiver cannot certify landing.
#include "GrappleTransfer.h"
#include "ReelKit.h"
#include <cstdio>
#include <cstdlib>

namespace
{
namespace L=Ingenuity::LineV1;
namespace M=GrappleMovement;
namespace R=Ingenuity::Reel;
#define CHECK(X) do { if (!(X)) { std::fprintf(stderr,"line %d: %s\n",__LINE__,#X); std::exit(1); } } while(false)

struct Walker
{
    L::Point Position{},Velocity{};
    double Energy=12000.;
    struct Receipt
    {
        Walker& Body;
        L::Point Travel,Speed;
        double Debit;
        bool Exact() const {return Debit>=0. && Debit<=Body.Energy;}
        void Accept()
        {
            Body.Position=Body.Position+Travel;
            Body.Velocity=Speed;
            Body.Energy-=Debit;
        }
    };
    Receipt Stage(const L::Proposal& P,L::Point Travel,L::Point Speed)
    {
        return {*this,Travel,Speed,P.InputJ};
    }
};

bool Replay(const char* View,L::Point Offset,L::Point Anchor)
{
    const auto Kit=ReelHost::Kit::Issue(10,11,{101,102,103,104,105,106,107,108,109});
    const auto Parts=R::Inspect(R::Field(),Kit.Installed);
    CHECK(Kit.Valid() && Parts.State==R::Result::Ready);
    const L::Point Base{0.,0.,1183.328};
    Walker Player{Base+L::Point{0.,0.,91.98617}};
    const auto Tip=Player.Position+Offset;
    const auto Pin=Base+Anchor;
    const double Paid=(Pin-Tip).Size()*.01+.75;
    L::Line Rope;
    L::Sample Start{{{1,2,3,4,5},1,1},{10,11,1,{},Tip},{20,21,1,{},Pin},Paid};
    CHECK(Rope.Create(Start,Parts.ReachM).Ok);
    ++Start.Tag.Step;
    CHECK(Rope.Latch(Start).Ok);
    M::Transfer Pull;
    const M::Clearance Seat{Start.B,3200.,450.,true};
    CHECK(Pull.Begin(Rope,Parts.Motor,Seat));
    int Peak=0;
    double Lift=0.,Drop=0.;
    for (int Frame=1223; Frame<=1395; ++Frame)
    {
        Pull.Input(true,Frame<1264 || (Frame>=1334 && Frame<1367),Frame>=1306 && Frame<1318);
        int Pass=0;
        double Elapsed=0.,Last=0.,LastOffered=0.;
        const auto Result=Pull.Interval(M::Transfer::FrameSeconds(1.f/24.f),[&](double Seconds){
            ++Pass;
            LastOffered=Seconds;
            const auto& Before=Rope.Read();
            L::Frame F;
            F.Tag=Before.Current.Tag;
            ++F.Tag.Step;
            F.A.Mount=Before.Current.A;
            F.A.Motion=L::Mobility::Free;
            F.A.InverseKg=.01;
            F.A.VelocityMs=Player.Velocity*.01;
            F.A.AccelerationMs2.Z=-9.8;
            F.A.OffsetM=(F.A.Mount.WorldCm-Player.Position)*.01;
            F.B.Mount=Seat.Anchor;
            F.B.Motion=L::Mobility::Fixed;
            F.AvailableJ=Player.Energy;
            F.PathClear=true;
            F.Seconds=Seconds;
            M::Transfer::RestOnFloor(F,Before,Player.Velocity==L::Point{} && Player.Position.Z-Base.Z<=93.);
            const auto Chord=F.B.Mount.WorldCm-F.A.Mount.WorldCm;
            const double Depart=Pull.Read().RateRadS*Parts.RadiusM-Chord.Dot(F.A.VelocityMs)/Chord.Size();
            const double Slack=Before.SlackM;
            const auto Status=Pull.Step(Rope,F,Seat,Player);
            Last=Pull.ConsumedSeconds();
            Elapsed+=Last;
            if (Status!=M::Outcome::Accepted || (Last<1.e-5 && (Pass<7 || Pass==48)))
                std::printf("%s f=%d pass=%d result=%d offered=%.12g used=%.12g depart=%.12g slack=%.12g rate=%.12g N=%.8f\n",
                    View,Frame,Pass,int(Status),Seconds,Last,Depart,Slack,Pull.Read().RateRadS*Parts.RadiusM,Pull.Read().TensionN);
            return Status;
        });
        const auto& Log=Pull.Read();
        const double Feet=Player.Position.Z-Base.Z-90.;
        Peak=std::max(Peak,Pass);
        if (Frame==1259 || Frame==1260 || Frame==1299 || Frame==1323 || Frame==1391 || Result!=M::Outcome::Accepted)
            std::printf("%s f=%d result=%d passes=%d offered=%.12g used=%.12g elapsed=%.12g feet=%.5f vz=%.5f paid=%.7f N=%.5f J=%.6f\n",
                View,Frame,int(Result),Pass,LastOffered,Last,Elapsed,Feet,Player.Velocity.Z,Rope.Read().Current.PaidM,Log.TensionN,Log.InputJ);
        if (Result!=M::Outcome::Accepted) return false;
        CHECK(std::abs(Elapsed-1./24.)<5.e-6 && Pass<=48);
        CHECK((Rope.Read().Current.A.WorldCm-(Player.Position+Offset)).Size()<1.e-6);
        CHECK(Rope.Read().Current.B==Seat.Anchor && Rope.Read().Current.PaidM>=Parts.Motor.MinimumM);
        CHECK(Log.TensionN>=0. && Log.TensionN<=Parts.Motor.BrakeN && Player.Energy>=0.);
        CHECK(std::abs(12000.-Player.Energy-Log.InputJ)<1.e-6 && std::abs(Log.BalanceJ())<1.e-5);
        if (Frame==1299) Lift=Feet;
        if (Frame==1323) Drop=Feet;
    }
    CHECK(Lift>25. && Drop<Lift-10. && Player.Position.Z-Base.Z>242.);
    CHECK(Pull.Release(Rope) && !Rope.Read().Live());
    std::printf("PASS %s peak=%d lift=%.5f lowered=%.5f\n",View,Peak,Lift,Drop);
    return true;
}
}

int main()
{
    const bool Third=Replay("Pier146G",{27.393,17.709,85.809},{17.098,59.514,440.});
    const bool First=Replay("Pier146EF",{27.485,-8.464,111.848},{21.991,-16.955,440.});
    return Third && First ? EXIT_SUCCESS : EXIT_FAILURE;
}
