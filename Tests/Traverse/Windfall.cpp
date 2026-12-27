#include "../../Source/UnwrittenLands/Traverse/Windfall.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace Traverse;

// Adjustable course in the forward/vertical plane. The fixtures span the
// lane. Sweep a conservative box enclosing the capsule along each chord.
struct Course
{
    Approach Live{{1,31,42},34.,90.,45.,.71,320.,320.,430.,86.,48.,70.,0.,1.,
                  Hand::None,true,true,true,true};
    Offset Position{};
    double Ceiling=1000.;
    bool Rock=false, Lost=false, ChangedInProbe=false, ChangedOnMove=false;
    bool InControl=false, Grounded=true;
    int Queries=0, Moves=0;
    double Minimum=1.e6, Elapsed=0.;
    Approach Measure() const { return Live; }
    bool At(Offset P) const
    {
        return !Lost && std::abs(P.Forward-Position.Forward)<.001 && std::abs(P.Up-Position.Up)<.001;
    }
    bool Valid(const Route& R) const
    {
        return R.Start.Seen==Live.Seen && Live.Permitted && Live.Supported && Live.Stable &&
            Live.Busy==Hand::None && Live.ExitNormalZ>=Live.WalkableZ;
    }
    bool Clear(Offset A, Offset B)
    {
        ++Queries;
        if (ChangedInProbe && Queries==3) ++Live.Seen.World;
        const double Low=std::min(A.Up,B.Up), High=std::max(A.Up,B.Up)+2.*Live.HalfHeight;
        const double Near=std::min(A.Forward,B.Forward)-Live.Radius;
        const double Far=std::max(A.Forward,B.Forward)+Live.Radius;
        if (High>=Ceiling) return false;
        if (Near<=Live.Face+Live.Thickness && Far>=Live.Face)
        {
            Minimum=std::min(Minimum,Low-Live.Rise);
            if (Low<=Live.Rise) return false;
        }
        return !Rock || Far<Live.Face+Live.Thickness+48. || Low>36.;
    }
    bool Begin() { InControl=true; Grounded=false; return true; }
    bool Move(Offset A, Offset B)
    {
        assert(At(A) && InControl && !Grounded);
        if (ChangedOnMove) return false;
        ++Moves;
        Position=B;
        return true;
    }
    bool Finish(bool Back)
    {
        assert(At(Back ? Offset{} : Offset{Route::Distance(Live),Live.ExitHeight}));
        if (!Back && !Live.Supported) return false;
        Grounded=true;
        InControl=false;
        return true;
    }
    void Release() { InControl=false; }
};

static Result Run(Crossing& C, Course& W, double Dt)
{
    const double Frames[]={.013,.041,.008,.18,.022};
    for (int I=0; C.Active() && I<400; ++I)
    {
        const double Frame=Dt==0. ? Frames[I%5] : Dt;
        W.Elapsed+=Frame;
        C.Advance(Frame,false,W);
    }
    assert(!C.Active() && !W.InControl);
    return C.State;
}

int main()
{
    const auto Vault=Action::Vault;
    const Approach Base=Course{}.Live;
    for (double Radius : {29.,34.,42.})
    {
        Course W;
        W.Live.Radius=Radius;
        W.Live.Rise=W.Live.Step-.01;
        Route R;
        assert(Preview(W.Live,Action::None,W,R)==Result::Step);
        W.Live.Rise+=.01;
        assert(Preview(W.Live,Vault,W,R)==Result::Step);
        W.Live.Rise+=.01;
        assert(Preview(W.Live,Action::None,W,R)==Result::NeedPress && !W.Queries);
        assert(Preview(W.Live,Vault,W,R)==Result::Ready);
        for (double Gap : {30.,50.,85.})
        for (double Depth : {5.,48.,85.})
        {
            R.Start.Face=Radius+Gap;
            R.Start.Thickness=Depth;
            for (int I=1; I<=Route::Segments; ++I)
                assert(R.At(I).Forward>R.At(I-1).Forward);
        }
        W.Live.ForwardSpeed=W.Live.Speed=119.99;
        assert(Select(W.Live,Vault)==Result::Pace);
        W.Live.ForwardSpeed=W.Live.Speed=120.;
        W.Live.ExitNormalZ=W.Live.WalkableZ;
        assert(Select(W.Live,Vault)==Result::Ready);
        W.Live.ExitNormalZ-=.0001;
        assert(Select(W.Live,Vault)==Result::Bank);
        W.Live.ExitNormalZ+=.0002;
        W.Live.Speed=760.;
        assert(Select(W.Live,Vault)==Result::Pace);
        for (double Epsilon : {-.01,0.,.01})
        {
            Approach Edge=Base;
            Edge.Radius=Radius;
            Edge.Face=Radius+30.+Epsilon;
            assert((Select(Edge,Vault)==Result::Ready)==(Epsilon>=0.));
            Edge.Face=Radius+85.+Epsilon;
            assert((Select(Edge,Vault)==Result::Ready)==(Epsilon<=0.));
            Edge.Face=Base.Face;
            Edge.ExitHeight=-Edge.Step+Epsilon;
            assert((Select(Edge,Vault)==Result::Ready)==(Epsilon>=0.));
            Edge.ExitHeight=Edge.Step+Epsilon;
            assert((Select(Edge,Vault)==Result::Ready)==(Epsilon<=0.));
            Edge.ExitHeight=0.;
            Edge.Rise=Edge.HalfHeight+Epsilon;
            assert((Select(Edge,Vault)==Result::Ready)==(Epsilon<=0.));
        }
    }
    for (double Dt : {1./24.,1./60.,1./165.,0.})
    {
        Course W;
        Crossing C;
        assert(C.Commit(1,Vault,Base.Seen,W)==Result::Crossing);
        assert(Run(C,W,Dt)==Result::Landed && W.Grounded && W.Minimum>=7.999);
        assert(C.Commit(1,Vault,Base.Seen,W)==Result::Stale);
        assert(W.Elapsed<=C.Path.Seconds+(Dt==0. ? .18 : Dt)+1.e-6);
        std::printf("dt_ms=%.3f (0=mixed) start=(0,0,90) end=(%.2f,0,%.2f) yaw=0 grounded=%d "
                    "clearance_cm=%.2f target_s=%.4f elapsed_s=%.4f chords=%d\n",
            Dt*1000.,W.Position.Forward,W.Position.Up+90.,int(W.Grounded),W.Minimum,C.Path.Seconds,W.Elapsed,W.Moves);
    }
    auto Refuse=[&](Course W, Result Expected)
    {
        Crossing C;
        assert(C.Commit(1,Vault,Base.Seen,W)==Expected);
        assert(!W.InControl && W.Grounded && W.Moves==0 && W.At({}));
        assert(C.Commit(1,Vault,Base.Seen,W)==Result::Stale);
    };
    Course W;
    W.Rock=true; Refuse(W,Result::Blocked);
    W={}; W.Live.Stable=false; W.Live.ExitOccupied=true; Refuse(W,Result::Blocked);
    W={}; W.Live.Stable=false; W.Live.Busy=Hand::Right; Refuse(W,Result::Load);
    W={}; W.Ceiling=190.; Refuse(W,Result::Blocked);
    W={}; W.Live.Supported=false; Refuse(W,Result::Bank);
    W={}; W.Live.ExitHeight=-46.; Refuse(W,Result::Bank);
    W={}; W.Live.ExitNormalZ=.5; Refuse(W,Result::Bank);
    W={}; W.Live.Permitted=false; Refuse(W,Result::Denied);
    W={}; W.Live.Grounded=false; Refuse(W,Result::Denied);
    W={}; W.Live.Stable=false; Refuse(W,Result::Denied);
    W={}; W.Live.Busy=Hand::Right; Refuse(W,Result::Load);
    W={}; W.Live.Speed=std::numeric_limits<double>::quiet_NaN(); Refuse(W,Result::Pace);
    W={}; W.Live.Seen.World++; Refuse(W,Result::Stale);
    W={}; W.Live.Seen.Obstacle++; Refuse(W,Result::Stale);
    W={}; W.ChangedInProbe=true; Refuse(W,Result::Stale);
    // Different interruptions must not spend the same edge twice.
    for (int I=0; I<8; ++I)
    {
        W={};
        Crossing C;
        assert(C.Commit(7,Vault,Base.Seen,W)==Result::Crossing);
        C.Advance(.1,false,W);
        C.Advance(.1,false,W);
        assert(W.Position.Up>0.);
        if (I==0) W.Rock=true;
        if (I==1) W.Live.Seen.World++;
        if (I==2) W.Live.Permitted=false;
        if (I==3) W.Live.Busy=Hand::Both;
        if (I==4) W.Live.Supported=false;
        if (I==5) W.Lost=true; // flight owns movement now
        if (I==6) { W.Position={-11.,0.}; W.Grounded=true; } // host correction
        const int Before=W.Moves;
        C.Advance(.016,I==7,W);
        const auto End=Run(C,W,0.);
        if (I==5 || I==6) assert(End==Result::Released && W.Moves==Before);
        else assert(End==Result::Returned && W.Grounded && W.At({}));
    }
    Crossing C;
    W={};
    assert(C.Commit(1,Vault,Base.Seen,W)==Result::Crossing);
    C.Advance(.08,false,W);
    W.Ceiling=150.; // escape closed as well
    assert(C.Advance(.02,true,W)==Result::Fall && !W.Grounded && !W.InControl);
    W={};
    assert(C.Commit(2,Vault,Base.Seen,W)==Result::Crossing);
    C.Advance(.05,false,W);
    assert(C.Advance(.501,false,W)==Result::Returned && W.Grounded && W.At({}));
    W={}; W.ChangedOnMove=true;
    assert(C.Commit(3,Vault,Base.Seen,W)==Result::Crossing);
    assert(C.Advance(.02,false,W)==Result::Fall && !W.InControl && W.Moves==0);
    puts("PASS step delegation, deliberate vault, arch, hidden rock, bank, load, revision, recovery, flight and correction");
}
