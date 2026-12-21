// Isolated host gameplay. Link the real Engineering headers, never a rope double.
#include "../../Source/UnwrittenLands/Tether/Shot.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <limits>

using namespace Tether;
#define CHECK(X) do { if (!(X)) { std::fprintf(stderr,"line %d: %s\n",__LINE__,#X); std::exit(1); } } while(false)

namespace
{
constexpr double FixtureSeconds = 1./60.;
constexpr Point Muzzle{0,12,107}, Eye{-40,0,120}, Forward{1,0,0};
constexpr End TestMount{7,7,5,{},Muzzle};
constexpr Line::Key Key{2,3,4,6,5};

// Camera can see a lip 9m away. An intervening thin screen can cross
// the lower flight path after launch. No simulated force or player motion.
struct Bank
{
    bool Cover=false, Lip=true, Corridor=true, Penetration=false;
    double Wall=900., Screen=1.e6, NormalX=-1.;
    unsigned Sweeps=0, Resolves=0, Sights=0;
    Id Revision=1;
    Point Seat{};
    bool Covered(Point P,double R) const { CHECK(P==Muzzle && R==3.); return Cover; }
    Point Sight(Point From,Point Far)
    {
        ++Sights;
        return Wall<Far.X ? Point{Wall,From.Y,From.Z} : Far;
    }
    bool Sweep(Point From, Point To, double R, FImpact& Hit)
    {
        ++Sweeps;
        const double X = std::min(Screen,Wall)-R;
        if (To.X<X || From.X>X) return false;
        const Point Centre=From+(To-From)*((X-From.X)/(To.X-From.X));
        Seat=Centre+Point{R,0,0};
        Hit={Centre,Seat,{NormalX,0.,std::sqrt(1.-NormalX*NormalX)},Penetration};
        return true;
    }
    bool ClearPath(Point,Point,bool) const { return Corridor; }
    bool Resolve(End& E)
    {
        ++Resolves;
        E={999,306,Revision,{0,Seat.Y,Seat.Z},Seat};
        return Lip && Screen>Wall;
    }
};

void Start(FShot& S, Bank& W, Line::Key K=Key, double ReachM=24.)
{
    S.SetFocus(true);
    S.Raise(true);
    CHECK(S.Trigger(true));
    CHECK(!S.Trigger(true));
    S.Launch(W,K,TestMount,Eye,Forward,-980.,ReachM);
    CHECK(!S.Pending);
}

void Fly(FShot& S,Bank& W,double Step=FixtureSeconds)
{
    for (int I=0; I<180 && S.Mode==EStage::Flight; ++I)
    {
        const unsigned Before=W.Sweeps;
        const double Paid=S.Read().Current.PaidM;
        S.Advance(W,Muzzle,Step ? Step : std::array{1./91.,1./30.,1./150.,1./58.}[I%4]);
        CHECK(W.Sweeps-Before<=12);
        CHECK(S.Read().Current.PaidM>=Paid && S.Read().Current.PaidM<=S.Read().CapacityM);
    }
    CHECK(S.Mode!=EStage::Flight);
}

void Return(FShot& S,Bank& W)
{
    CHECK(!S.Loaded() && S.Mode==EStage::Recall);
    const auto Contacts=W.Resolves;
    for (int I=0; I<40 && S.Mode!=EStage::Ready; ++I)
    {
        const double Paid=S.Read().Current.PaidM;
        S.Advance(W,Muzzle,FixtureSeconds);
        CHECK(S.Read().Current.PaidM<=Paid && !S.Loaded() && W.Resolves==Contacts);
    }
    CHECK(S.Mode==EStage::Ready && S.Cue==ECue::Returned && !S.Read().Live());
}

// A real low arc and swept sphere against a wall or horizontal ground.
// A declined clamp must not leave the fixed head waiting for its motor.
struct Solid : Bank
{
    Point Target{},Normal{};
    bool Grip=false;
    bool GripSelected() const { return Grip; }
    Point Sight(Point,Point) const { return Target; }
    bool Sweep(Point A,Point B,double R,FImpact& Hit)
    {
        const double D=(A-Target).Dot(Normal)-R;
        const double V=(A-B).Dot(Normal);
        if (V<=0. || D<0. || D>V) return false;
        const Point C=A+(B-A)*(D/V);
        Seat=C-Normal*R;
        Hit={C,Seat,Normal,false};
        return true;
    }
};
void FieldHits()
{
    for (double Hz:{24.,30.,60.,120.})
    for (const Point Offset:{Point{200,0,-160},Point{650,0,-160},Point{1600,0,-160},
        Point{2350,0,-160},Point{300,0,-60},Point{600,0,0},Point{600,0,900},Point{500,0,2200}})
    {
        FShot S;
        Solid W;
        W.Target=Muzzle+Offset;
        W.Normal=Offset.Z==-160. ? Point{0,0,1} : Point{-1,0,0};
        S.SetFocus(true);
        S.Raise(true);
        CHECK(S.Trigger(true));
        S.Launch(W,Key,TestMount,Muzzle,Offset*(1./Offset.Size()),-980.,24.);
        for (int I=0;I<150 && S.Mode==EStage::Flight;++I)
            S.Advance(W,Muzzle,1./Hz,true);
        CHECK(S.Mode==EStage::Seated && S.Cue==ECue::Caught && S.Head==W.Seat);
        S.Advance(W,Muzzle,1./Hz);
        CHECK(S.Mode==EStage::Seated);
        ++W.Revision;
        S.Advance(W,Muzzle,1./Hz);
        CHECK(S.Mode==EStage::Ready && S.Cue==ECue::Lost);
    }
}
Point Crossing(double Step)
{
    FShot S;
    Bank W;
    Start(S,W);
    CHECK(S.Mode==EStage::Flight && S.Cue==ECue::Fired && S.Loaded());
    CHECK(S.Read().Current.Tag.Route==1 && S.Read().Current.PaidM==0.);
    Fly(S,W,Step);
    CHECK(S.Mode==EStage::Seated && S.Cue==ECue::Caught && S.Loaded());
    CHECK(S.Read().Current.Tag.Route==2 && S.Read().Current.B.Body==999);
    CHECK((S.Head-Point{900,0,120}).Size()<.5);
    CHECK(std::abs(S.Read().RoutedM-(S.Head-Muzzle).Size()/100.)<1.e-8);
    CHECK(std::abs(S.Read().SlackM-.75)<1.e-8);
    const auto Contact=S.Head;
    const double Paid=S.Read().Current.PaidM;
    S.Trigger(false);
    S.Raise(false);
    S.SetFocus(false);
    S.Advance(W,Muzzle+Point{40,0,0},.24);
    CHECK(S.Mode==EStage::Seated && S.Read().Current.PaidM==Paid && S.Read().SlackM>1.14);
    CHECK(S.Head==Contact && S.Read().Current.B.WorldCm==Contact);
    Ingenuity::Flex::Span<12> Span;
    bool Changed=false;
    CHECK(Line::Shape(Span,S.Read(),Muzzle,FixtureSeconds,Changed).Ok && Changed);
    CHECK(Span.Nodes.front()==S.Read().Current.A.WorldCm-Muzzle && Span.Nodes.back()==Contact-Muzzle);
    CHECK(Span.Nodes[6].Z < -50.);
    S.Release();
    CHECK(!S.Loaded() && !S.Read().Live() && S.Cue==ECue::Released);
    const auto Serial=S.Serial;
    S.Release();
    CHECK(S.Serial==Serial);
    S.Advance(W,Muzzle,FixtureSeconds);
    CHECK(S.Read().Current.Tag.Route==3 && S.Read().Mode==Line::Phase::Recalling);
    Return(S,W);
    return Contact;
}

void Rejections()
{
    Bank W;
    FShot S;
    W.Cover=true;
    Start(S,W);
    CHECK(S.Cue==ECue::Blocked && !S.Loaded() && !W.Sweeps && !W.Sights);
    W.Cover=false;
    S.Trigger(false);
    Start(S,W);
    S.Advance(W,Muzzle,FixtureSeconds);
    W.Screen=83.;
    Fly(S,W);
    CHECK(S.Cue==ECue::Glanced && S.Head.X<84.);
    W.Screen=1.e6;
    Return(S,W);
    CHECK(!S.Trigger(true)); // still held, no automatic retry
    S.Trigger(false);

    for (int I=0; I<6; ++I)
    {
        W=Bank{};
        if (I==0) W.Lip=false;
        if (I==1) W.Penetration=true;
        if (I==2) W.Wall=2800.;
        if (I==3) W.NormalX=-.02;
        if (I==4) W.Wall=29.;
        if (I==5) W.Wall=2400.01;
        Start(S,W);
        Fly(S,W);
        CHECK(!S.Loaded() && !S.Read().Live());
        if (I==0 || I==3) CHECK(S.Cue==ECue::Glanced);
        if (I==2) CHECK(S.Cue==ECue::Missed);
        if (I==1 || I==4 || I==5) CHECK(S.Cue==ECue::Blocked);
        Return(S,W);
        S.Trigger(false);
    }
}

void Invalidation()
{
    for (int I=0; I<5; ++I)
    {
        FShot S;
        Bank W;
        Start(S,W);
        Fly(S,W);
        CHECK(S.Loaded());
        if (I==0) ++W.Revision;
        if (I==1) W.Corridor=false;
        if (I==2) W.Lip=false;
        if (I==3) W.Seat.Y+=1.;
        S.Advance(W,I==4 ? Muzzle-Point{120,0,0} : Muzzle,FixtureSeconds);
        CHECK(S.Mode==EStage::Ready && S.Cue==ECue::Lost && !S.Read().Live());
    }
    FShot S;
    Bank W;
    S.SetFocus(true); S.Raise(true);
    CHECK(S.Trigger(true));
    S.SetFocus(false);
    S.Launch(W,Key,TestMount,Eye,Forward,-980.,24.);
    CHECK(!S.Loaded() && !S.Pending && !S.Up);
    Start(S,W);
    S.Advance(W,Muzzle,.2);
    CHECK(!W.Sweeps && !S.Loaded());
    Return(S,W);
    S.Trigger(false);
    Start(S,W);
    S.Advance(W,Muzzle,FixtureSeconds);
    S.SetFocus(false);
    S.Advance(W,Muzzle,FixtureSeconds);
    CHECK(!S.Loaded());
    S.Reset();
    CHECK(!S.Read().Live() && !S.Held);
    Start(S,W,{2,3,0,6,5});
    CHECK(!S.Read().Live() && S.Cue==ECue::Blocked);
    S.Trigger(false);
    Start(S,W);
    S.Advance(W,Muzzle,std::numeric_limits<double>::quiet_NaN());
    CHECK(S.Cue==ECue::Lost && !S.Read().Live());
    S.Reset();
    Start(S,W);
    S.Advance(W,Muzzle,FixtureSeconds);
    S.Release();
    S.Reset(); // travel
    CHECK(!S.Read().Live() && S.Mode==EStage::Ready);
}

void RefitRange()
{
    Bank W;
    FShot S;
    Start(S,W,Key,8.);
    CHECK(S.Read().CapacityM==8.);
    Fly(S,W);
    CHECK(S.Mode==EStage::Recall && !W.Resolves);
    Return(S,W);
    S.Trigger(false);
    auto NextKey=Key;
    ++NextKey.Line;
    End Revised=TestMount;
    ++Revised.Generation;
    CHECK(S.Trigger(true));
    S.Launch(W,NextKey,Revised,Eye,Forward,-980.,9.2);
    Fly(S,W);
    CHECK(S.Mode==EStage::Seated && S.Read().Current.A==Revised);
    CHECK(S.Read().Current.PaidM==9.2 && S.Read().SlackM<.21);
    S.Release();
    Return(S,W);
    S.Trigger(false);
    Start(S,W,NextKey,0.);
    CHECK(S.Cue==ECue::Blocked && S.Mode==EStage::Ready);
}

void Measure()
{
    using Clock=std::chrono::steady_clock;
    constexpr int Count=4096;
    std::array<double,Count> Samples{};
    Bank W;
    FShot S;
    double Sum=0.;
    const auto Begin=Clock::now();
    for (int I=0; I<Count; ++I)
    {
        auto K=Key; K.Line+=I;
        const auto Time=Clock::now();
        Start(S,W,K);
        Fly(S,W);
        CHECK(S.Read().Current.Tag.Identity==K && S.Mode==EStage::Seated);
        Sum+=S.Read().Current.PaidM;
        S.Release();
        Return(S,W);
        S.Trigger(false);
        Samples[I]=std::chrono::duration<double,std::micro>(Clock::now()-Time).count();
    }
    const auto Elapsed=std::chrono::duration<double>(Clock::now()-Begin).count();
    std::sort(Samples.begin(),Samples.end());
    std::printf("Portable 60Hz shot/catch/recall cycles incl. checks only, %d cycles in %.6fs, "
        "median %.3f p95 %.3f p99 %.3f max %.3f us, sweeps %u, sum %.3fm\n",
        Count,Elapsed,Samples[Count/2],Samples[Count*95/100],Samples[Count*99/100],Samples.back(),W.Sweeps,Sum);
}
}

int main()
{
    FieldHits();
    const auto A30=Crossing(1./30.);
    for (double Step : {1./60.,1./120.,0.}) CHECK((A30-Crossing(Step)).Size()<.02);
    Rejections();
    Invalidation();
    RefitRange();
    Measure();
    std::printf("PASS portable Tether + shared span. Impact %.4f %.4f %.4f cm\n",A30.X,A30.Y,A30.Z);
}
