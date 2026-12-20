// Standalone C++20, include Source/UnwrittenLands/Equipment. The logged
// contact coordinates are rounded to .001 cm. Replay the actual transfer,
// assembly and drive. This collision-free receiver cannot certify landing.
#include "GrappleTransfer.h"
#include "GrappleIntent.h"
#include "ReelKit.h"
#include "../../Source/UnwrittenLands/Tether/Shot.h"
#include "../../Source/UnwrittenLands/Tether/HookSeat.h"
#include "../../Source/UnwrittenLands/Tether/ThrowerFit.h"
#include <cstdio>
#include <cstdlib>
#include <string_view>

namespace
{
namespace L=Ingenuity::LineV1;
namespace M=GrappleMovement;
namespace R=Ingenuity::Reel;
namespace G=Tether::ThrowerFit;
namespace H=Tether::HookSeat;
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

// Plane for the underside only. This exercises the actual head sweep
// subdivision, ballistic compensation and reach checks, not UE collision.
struct Receiver
{
    L::Point Base,Incoming{};
    L::End Pin{};
    bool Covered(L::Point,double) const {return false;}
    bool ClearPath(L::Point,L::Point,bool) const {return true;}
    L::Point Sight(L::Point Eye,L::Point Far) const
    {
        const auto Ray=Far-Eye;
        CHECK(Ray.Z>0. && Far.Z>Base.Z+440.);
        return Eye+Ray*((Base.Z+440.-Eye.Z)/Ray.Z);
    }
    bool Sweep(L::Point From,L::Point To,double Radius,Tether::FImpact& Hit)
    {
        const auto Segment=To-From;
        const double Level=Base.Z+440.-Radius;
        if (Segment.Z<=0. || From.Z>=Level || To.Z<Level) return false;
        const auto Centre=From+Segment*((Level-From.Z)/Segment.Z);
        const auto Contact=Centre+L::Point{0.,0.,Radius};
        const auto Local=Contact-(Base+L::Point{16.,0.,450.});
        if (std::abs(Local.X)>21. || std::abs(Local.Y)>101.) return false;
        Hit={Centre,Contact,{0.,0.,-1.},false};
        Incoming=Segment*(1./Segment.Size());
        Pin={0x50494552u,1,7,{Local.X/.42,Local.Y/2.02,Local.Z/.2},Contact};
        return true;
    }
    bool Resolve(L::End& Out) const { Out=Pin; return Pin.Body!=0; }
};

struct PoseCase
{
    const char* Name;
    L::Point Tip,Hit; // rounded predictions used only for comparison in --shot
    L::Point Eye;
    bool LowerWrist;
};

// Yaw zero in the pier route. The camera samples are inputs, not a new
// camera model. Apply the fixture's wrist pitch and roll to the real grip.
L::Point Muzzle(L::Point Forward,bool Flying,bool LowerWrist)
{
    const double Low=1.-G::Ease(LowerWrist ? 1.-G::RaiseRate/24. : 1.);
    const auto Palm=L::Point{0.,G::Palm.Y,64.-G::ChestDrop}+Forward*G::Palm.X+
        G::Brace(Forward,{1.,0.,0.},0.,Low,Flying);
    const double Rad=std::numbers::pi/180.;
    const double Pitch=std::atan2(Forward.Z,Forward.X)+G::LowerPitch*Low*Rad;
    const double Roll=G::LowerRoll*Low*Rad;
    const L::Point Axis{std::cos(Pitch),0.,std::sin(Pitch)};
    const L::Point Up{-Axis.Z*std::cos(Roll),std::sin(Roll),Axis.X*std::cos(Roll)};
    return Palm-Axis*G::RightGrip.X-Up*G::RightGrip.Z;
}

void Fire(Tether::FShot& Shot,Receiver& Beam,const PoseCase& Case,const R::Report& Parts,L::Point Body,bool Continuous)
{
    const auto Eye=Beam.Base+Case.Eye;
    const auto Aim=Beam.Base+L::Point{17.,18.,440.}-Eye;
    const auto Forward=Aim*(1./Aim.Size());
    const auto Start=Body+Muzzle(Forward,false,false);
    Shot.SetFocus(true);
    Shot.Raise(true);
    M::PullGesture Gesture;
    Gesture.Start(Shot.Trigger(true));
    CHECK(Gesture.Waiting());
    Shot.Launch(Beam,{1,2,3,4,5},Tether::FFittedLine::Mount(Parts,Parts.Motor.Owner,Start),
        Eye,Forward,-980.,Parts.ReachM);
    Shot.Advance(Beam,Start,1./24.);
    CHECK(Shot.Mode==Tether::EStage::Flight);
    CHECK(!Gesture.Consume(Shot.Mode,Continuous,1./24.));
    if (!Continuous) Shot.Trigger(false);
    Shot.Raise(!Case.LowerWrist);
    Shot.Advance(Beam,Body+Muzzle(Forward,true,!Shot.Up),1./24.);
    CHECK(Shot.Mode==Tether::EStage::Seated && Shot.Read().Current.B==Beam.Pin);
    int Requests=0;
    for (int i=1;i<=8;++i) Requests+=Gesture.Consume(Shot.Mode,Shot.Held && Shot.Up,1./24.);
    CHECK(Requests==int(Continuous) && !Gesture.Waiting());
    const auto& S=Shot.Read().Current;
    const auto Offset=Tether::FFittedLine::CatchOffset(Parts,3200.,S.A.WorldCm,Body);
    CHECK(Offset && (*Offset-Case.Tip).Size()<.002);
    CHECK((S.B.WorldCm-Beam.Base-Case.Hit).Size()<.002);
    CHECK(std::abs(Shot.Read().SlackM-.75)<1.e-8);
    const H::Support Original{H::Kind::BrassBeam,55,S.B,3200.,450.,S.Tag.Identity,S.Tag.Route};
    const H::Observation Now{Original,S.Tag,true,true,{0.,0.,-1.},Beam.Incoming};
    CHECK(H::Check(Shot.Read(),Parts,Original,Now)==H::Fit::Engaged);
    const auto Direction=S.B.WorldCm-S.A.WorldCm;
    CHECK(Direction.Z>=.94*Direction.Size());
    std::printf("%s swept tip=%.6f,%.6f,%.6f hit=%.6f,%.6f,%.6f\n",
        Case.Name,Offset->X,Offset->Y,Offset->Z,Beam.Pin.WorldCm.X-Beam.Base.X,
        Beam.Pin.WorldCm.Y-Beam.Base.Y,Beam.Pin.WorldCm.Z-Beam.Base.Z);
}

bool Replay(const char* View,L::Point Offset,L::Point Anchor,bool CheckStep=false,const PoseCase* Fired=nullptr,bool Continuous=false)
{
    const auto Kit=ReelHost::Kit::Issue(10,11,{101,102,103,104,105,106,107,108,109});
    const auto Parts=R::Inspect(R::Field(),Kit.Installed);
    CHECK(Kit.Valid() && Parts.State==R::Result::Ready);
    const L::Point Base{0.,0.,1183.328};
    Walker Player{Base+L::Point{0.,0.,91.98617}};
    Receiver Beam{Base};
    Tether::FShot Shot;
    std::optional<L::Line> Recorded;
    if (Fired)
    {
        Fire(Shot,Beam,*Fired,Parts,Player.Position,Continuous);
        Offset=Shot.Read().Current.A.WorldCm-Player.Position;
    }
    else
    {
        const auto Tip=Player.Position+Offset;
        const auto Pin=Base+Anchor;
        const double Paid=(Pin-Tip).Size()*.01+.75;
        L::Sample Start{{{1,2,3,4,5},1,1},{10,11,1,{},Tip},{20,21,1,{},Pin},Paid};
        CHECK(Recorded.emplace().Create(Start,Parts.ReachM).Ok);
        ++Start.Tag.Step;
        CHECK(Recorded->Latch(Start).Ok);
    }
    const auto& State=Fired ? Shot.Read() : Recorded->Read();
    M::Transfer Pull;
    const M::Clearance Seat{State.Current.B,3200.,450.,true};
    auto Begin=[&](L::Line& Line){return Pull.Begin(Line,Parts.Motor,Seat);};
    CHECK(Fired ? Shot.ClaimLine(State.Current.Tag,Begin) : Begin(*Recorded));
    int Peak=0;
    double Lift=0.,Drop=0.;
    for (int Frame=1223; Frame<=1395; ++Frame)
    {
        Pull.Input(true,Continuous || Frame<1264 || (Frame>=1334 && Frame<1367),!Continuous && Frame>=1306 && Frame<1318);
        int Pass=0;
        double Elapsed=0.,Last=0.,LastOffered=0.;
        auto Step=[&](L::Line& Rope,double Seconds){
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
        };
        M::Outcome Result=M::Outcome::Invalid;
        auto Advance=[&](L::Line& Line){
            Result=Pull.Interval(M::Transfer::FrameSeconds(1.f/24.f),[&](double Seconds){return Step(Line,Seconds);});
            return Result==M::Outcome::Accepted;
        };
        const bool Kept=Fired ? Shot.WithLine(Pull.Read().Tag,Advance) : Advance(*Recorded);
        if (Fired && !Kept) return false;
        const auto& Log=Pull.Read();
        const double Feet=Player.Position.Z-Base.Z-90.;
        Peak=std::max(Peak,Pass);
        if (Frame==1259 || Frame==1260 || Frame==1299 || Frame==1323 || Frame==1391 || Result!=M::Outcome::Accepted)
            std::printf("%s f=%d result=%d passes=%d offered=%.12g used=%.12g elapsed=%.12g feet=%.5f vz=%.5f paid=%.7f N=%.5f J=%.6f\n",
                View,Frame,int(Result),Pass,LastOffered,Last,Elapsed,Feet,Player.Velocity.Z,State.Current.PaidM,Log.TensionN,Log.InputJ);
        if (Result!=M::Outcome::Accepted) return false;
        CHECK(std::abs(Elapsed-1./24.)<5.e-6 && Pass<=48);
        CHECK((State.Current.A.WorldCm-(Player.Position+Offset)).Size()<1.e-6);
        CHECK(State.Current.B==Seat.Anchor && State.Current.PaidM>=Parts.Motor.MinimumM);
        CHECK(Log.TensionN>=0. && Log.TensionN<=Parts.Motor.BrakeN && Player.Energy>=0.);
        CHECK(std::abs(12000.-Player.Energy-Log.InputJ)<1.e-6 && std::abs(Log.BalanceJ())<1.e-5);
        if (Frame==1299) Lift=Feet;
        if (Frame==1323) Drop=Feet;
    }
    CHECK(Lift>25. && (Continuous || Drop<Lift-10.) && Player.Position.Z-Base.Z>242.);
    // W is processed before the next transfer. Check its kinematic
    // prerequisites at that instant without advancing the body onto the
    // platform. Only UE can check the sweep and five actual floor hits.
    const auto Local=Player.Position-Base;
    const double Above=Local.Z-90.-165.,Reach=71.-Local.X,Speed=Player.Velocity.Size();
    const bool InRange=Above>=2. && Above<=35. && Reach>=0. && Reach<=88. &&
        std::abs(Local.Y)<=46. && Speed<=55.;
    CHECK(InRange==(M::Position(Above,Reach,Local.Y,Speed)==M::Approach::AtLip));
    std::printf("%s W range=%d above=%.4f reach=%.4f side=%.4f speed=%.4f\n",
        View,int(InRange),Above,Reach,Local.Y,Speed);
    if (Fired)
    {
        CHECK(!Shot.WithLine(Pull.Read().Tag,[&](L::Line& Line){return Pull.Release(Line);}));
        CHECK(Shot.Mode==Tether::EStage::Recall && !Shot.Claimed());
        const auto ReturnTo=Player.Position+Offset;
        for (int I=0; I<8 && Shot.Mode==Tether::EStage::Recall; ++I)
            Shot.Advance(Beam,ReturnTo,1./24.);
        CHECK(Shot.Mode==Tether::EStage::Ready && Shot.Head==ReturnTo);
    }
    else CHECK(Pull.Release(*Recorded) && !Recorded->Read().Live());
    if (CheckStep && !InRange) return false;
    std::printf("PASS %s peak=%d lift=%.5f lowered=%.5f\n",View,Peak,Lift,Drop);
    return true;
}
}

int main(int Count,char** Values)
{
    using D=M::Approach;
    using S=Tether::EStage;
    for (int Hz:{10,24,30,60,120})
    {
        M::PullGesture G;
        G.Start(true);
        int Counted=0;
        for (int i=0;i<Hz;++i)
        {
            const bool Start=G.Consume(i ? S::Seated : S::Flight,true,1./Hz);
            CHECK(!Start || double(i+1)/Hz>=.2);
            Counted+=Start;
        }
        CHECK(Counted==1);
    }
    for (auto Stage:{S::Stowed,S::Ready,S::Recall,S::Flight,S::Seated})
    {
        M::PullGesture G;
        G.Start(true);
        CHECK(!G.Consume(Stage,Stage!=S::Seated && Stage!=S::Flight,.2));
        CHECK(!G.Consume(S::Seated,true,.2));
    }
    M::DeckGesture Step;
    CHECK(!Step.Consume(true,false,true,false,D::AtLip));
    CHECK(!Step.Consume(true,true,true,false,D::Wind));
    CHECK(!Step.Consume(true,false,true,false,D::Settle));
    CHECK(Step.Consume(true,false,true,false,D::AtLip));
    CHECK(!Step.Consume(true,false,true,false,D::AtLip));
    for (int Cancel=0;Cancel<3;++Cancel)
    {
        CHECK(!Step.Consume(true,true,true,false,D::Wind));
        CHECK(!Step.Consume(Cancel!=0,false,Cancel!=1,Cancel==2,D::AtLip));
        CHECK(!Step.Consume(true,false,true,false,D::AtLip));
    }
    const bool Continuous=Count==2 && std::string_view(Values[1])=="--hold";
    const bool Fired=Continuous || (Count==2 && std::string_view(Values[1])=="--shot");
    if (Fired || (Count==2 && std::string_view(Values[1])=="--brace"))
    {
        // Predictions, not recordings. Both home shoulders converge to
        // +18 cm before the shot. Test raised and one 24 Hz tick of
        // wrist lowering at each camera distance. The 3 cm head hits the
        // underside before its centre reaches the x=17 cm sight point.
        constexpr L::Point Near{-118.902109,18.,47.032451},Standard{-311.856098,18.,46.986064},
            Far{-592.983317,18.,46.986001};
        constexpr PoseCase Cases[]={
            {"150-up",   {11.957,18.,109.352},{16.936,18.,440.},Near,false},
            {"150-wrist",{14.226,17.709,109.248},{16.936,18.,440.},Near,true},
            {"325-up",   {20.624,18.,107.773},{17.046,18.,440.},Standard,false},
            {"325-wrist",{22.708,17.709,106.869},{17.046,18.,440.},Standard,true},
            {"600-up",   {27.001,18.,104.182},{17.124,18.,440.},Far,false},
            {"600-wrist",{28.722,17.709,102.700},{17.124,18.,440.},Far,true}
        };
        bool Ready=true;
        if (Continuous && !Replay("First-held",{27.485,-8.464,111.848},{21.991,-16.955,440.},true,nullptr,true)) Ready=false;
        for (const auto& Case:Cases)
            if ((!Continuous || !Case.LowerWrist) &&
                !Replay(Case.Name,Case.Tip,Case.Hit,true,Fired ? &Case : nullptr,Continuous)) Ready=false;
        return Ready ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (Count!=1) return EXIT_FAILURE;
    const bool Third=Replay("Pier146G",{27.393,17.709,85.809},{17.098,59.514,440.});
    const bool First=Replay("Pier146EF",{27.485,-8.464,111.848},{21.991,-16.955,440.});
    return Third && First ? EXIT_SUCCESS : EXIT_FAILURE;
}
