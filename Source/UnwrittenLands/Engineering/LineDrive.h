#pragma once
#include "SharedLine.h"

// Direct, unilateral line only. All mechanics in SI. The host supplies
// collision-cleared body states from the current step and consumes the
// accepted reactions once. No integration or movement of game actors here.
namespace Ingenuity::LineV1
{
enum class Mobility { Missing,Fixed,Free,Blocked };
enum class Command { Brake,Wind,PayOut };
enum class Response { Unavailable,Slack,Hold,Winding,Lowering,EndStop,Stalled,Overload,Obstructed };
inline constexpr double MaxStepS=1./120.;
// Subdivide a frame, resolving anchors again each time. Account for any
// partial step at take-up. Never compress a long hitch into one impulse.
inline int Steps(double Seconds)
{
    if (!Flex::ContactDetail::FiniteCm(Seconds) || Seconds<1.e-6 || Seconds>.2) return 0;
    return std::max(1,int(std::ceil(Seconds/MaxStepS-1.e-9)));
}
struct Profile
{
    // Zero default is deliberately unavailable. Positive winding takes
    // line in. Fixed effective drum radius. No electrical regeneration.
    double RadiusM=0.,StallNm=0.,FreeRadS=0.,PowerW=0.,Efficiency=0.;
    double BrakeN=0.,CatchLimitNs=0.,AccelMs2=0.,DescentMs=0.,MinimumM=0.;
    // Input-side rotational energy expressed at drum angular speed.
    // The drive and its assembly bindings are optional for legacy rigs.
    double InertiaKgM2=0.;
    Id Device=0,Revision=0,Owner=0;
    bool Valid() const
    {
        using Flex::ContactDetail::FiniteCm;
        for (double V:{RadiusM,StallNm,FreeRadS,PowerW,Efficiency,BrakeN,CatchLimitNs,AccelMs2,DescentMs})
            if (!FiniteCm(V) || V<=0.) return false;
        return FiniteCm(InertiaKgM2) && InertiaKgM2>=0. &&
            ((!Device && !Revision && !Owner) || (Device && Revision && Owner)) && RadiusM>=.001 && RadiusM<=10. && FreeRadS*RadiusM<=100. &&
            DescentMs<=100. && AccelMs2<=1000. && Efficiency<=1. &&
            FiniteCm(MinimumM) && MinimumM>=0.;
    }
};

struct Body
{
    End Mount{};
    Mobility Motion=Mobility::Missing;
    // World axes. Centre velocity before this step, external acceleration
    // (including gravity where appropriate), angular rate, world offset
    // from centre of mass. Resolve these from the local contact every step.
    Point VelocityMs{},AccelerationMs2{},OmegaRadS{},OffsetM{};
    double InverseKg=0.;
    Point InvPrincipal{},AxisX{1.,0.,0.},AxisY{0.,1.,0.}; // inverse kg m^2
    Point AtPoint() const {return VelocityMs+Flex::ContactDetail::Cross(OmegaRadS,OffsetM);}
    Point SpinChange(Point Moment) const
    {
        const auto Z=Flex::ContactDetail::Cross(AxisX,AxisY);
        return AxisX*(AxisX.Dot(Moment)*InvPrincipal.X)+AxisY*(AxisY.Dot(Moment)*InvPrincipal.Y)
            +Z*(Z.Dot(Moment)*InvPrincipal.Z);
    }
    Point Change(Point Impulse) const
    {
        using Flex::ContactDetail::Cross;
        return Impulse*InverseKg+Cross(SpinChange(Cross(OffsetM,Impulse)),OffsetM);
    }
    bool Valid(const End& Expected) const
    {
        using Flex::ContactDetail::FiniteCm;
        if (!Detail::Valid(Mount) || !Detail::SameMount(Mount,Expected) ||
            (Mount.WorldCm-Expected.WorldCm).Size()>1.e-6 || !FiniteCm(VelocityMs) || !FiniteCm(AccelerationMs2) ||
            !FiniteCm(OmegaRadS) || !FiniteCm(OffsetM) || !FiniteCm(InverseKg) ||
            !FiniteCm(InvPrincipal) || !FiniteCm(AxisX) || !FiniteCm(AxisY) ||
            std::abs(AxisX.Dot(AxisY))>1.e-7 || std::abs(AxisX.Size()-1.)>1.e-7 ||
            std::abs(AxisY.Size()-1.)>1.e-7 || OffsetM.Size()>1000. ||
            InvPrincipal.X<0. || InvPrincipal.Y<0. || InvPrincipal.Z<0.) return false;
        if (Motion==Mobility::Free)
            return InverseKg>0. && AtPoint().Size()<=1000. && AccelerationMs2.Size()<=10000.;
        return (Motion==Mobility::Fixed || Motion==Mobility::Blocked) &&
            InverseKg==0. && InvPrincipal==Point{} && VelocityMs==Point{} &&
            AccelerationMs2==Point{} && OmegaRadS==Point{};
    }
};
// Optional second, stationary face. The host proves adjacency and time
// of contact at the actual capsule, then sweeps both legs before commit.
struct FloorJoin
{
    Point Normal{};
    double Seconds=0.; // from start of the offered interval
    bool Requested() const {return Normal!=Point{} || Seconds!=0.;}
};
struct Frame
{
    Stamp Tag{};
    Body A{},B{};
    double Seconds=0.,AvailableJ=0.;
    Command Intent=Command::Brake;
    bool PathClear=false;
    // Optional instantaneous, stationary, frictionless contact at A's
    // centre. The owner remeasures the plane at each accepted position.
    Point GroundNormal{};
    FloorJoin GroundJoin{};
    // Optional governor on requested winding speed. Never raises a rating.
    double WindLimitMs=0.;
};
struct Reaction
{
    Point WorldCm{},TravelM{},ImpulseNs{},MomentNms{},CatchNs{},OffsetAfterM{};
    // Add once to linear momentum alongside the cable-only ImpulseNs.
    Point GroundNs{};
    // First leg from WorldCm. TravelM is still the total. The plastic
    // impulse below is INCLUDED in GroundNs, never applied a second time.
    Point JoinTravelM{},JoinImpactNs{};
    bool operator==(const Reaction&) const=default;
};
struct Proposal
{
    Stamp Tag{};
    Id Ticket=0;
    Response Status=Response::Unavailable;
    const char* Why="Not prepared";
    Reaction A{},B{};
    double Seconds=0.,PaidM=0.,RateMs=0.,TensionN=0.,ShaftNm=0.;
    double InputJ=0.,BodyJ=0.,HeatJ=0.,ImpactJ=0.,RotorJ=0.;
    // No ticket or debit. A fresh free proposal and clearance are required.
    bool GroundLifted=false;
    bool EndsLine() const {return Status==Response::Overload || Status==Response::Obstructed;}
};
struct Acceptance
{
    Stamp Tag{};
    Id Ticket=0;
    Reaction A{},B{};
    double DebitJ=0.;
};
struct Ledger
{
    Stamp Tag{};
    double PhaseRad=0.,RateRadS=0.,InputJ=0.,BodyJ=0.,HeatJ=0.,ImpactJ=0.;
    double TensionN=0.,LoadFraction=0.,RotorJ=0.;
    Response Status=Response::Unavailable;
    double BalanceJ() const {return InputJ-BodyJ-HeatJ-RotorJ;}
};

class Drive
{
    Profile Motor{};
    Stamp Origin{};
    Id Serial=0;
    Proposal Pending{};
    Ledger Book{};
    bool Bound=false;
    struct Stroke
    {
        double Begin=0.,EndRate=0.,Duration=0.;
        double Rate(double T) const {return Begin+(EndRate-Begin)*(T/Duration);}
        double Travel(double T) const {return .5*(Begin+Rate(T))*T;}
    };
    static Reaction At(const Body& Part,Point MidOffset,Point Shock,Point Smooth,double Time)
    {
        using Flex::ContactDetail::Cross;
        const auto Kick=Cross(Part.OffsetM,Shock);
        const auto Moment=Cross(MidOffset,Smooth);
        const auto Velocity=Part.VelocityMs+Part.AccelerationMs2*(.5*Time)+(Shock+Smooth*.5)*Part.InverseKg;
        const auto Spin=Part.OmegaRadS+Part.SpinChange(Kick+Moment*.5);
        const auto Swing=Cross(Spin,MidOffset)*Time;
        return {Part.Mount.WorldCm,Velocity*Time+Swing,Shock+Smooth,Kick+Moment,Shock,Part.OffsetM+Swing};
    }
    // During free travel the squared gap is quartic. Partition its
    // derivative at the quadratic turning points. A brief interior maximum
    // can catch the line even when both frame boundaries are slack.
    template<class GapTest>
    static double FirstContact(Point R,Point V,Point Acc,double Length,Stroke Feed,GapTest Gap)
    {
        const double H=Feed.Duration;
        const double A=(Feed.EndRate-Feed.Begin)/H;
        const double EndGap=Gap(H);
        if (std::max(R.Size()-Length,EndGap)+(Acc.Size()+std::abs(A))*H*H*.125<=1.e-10) return H;
        const double C1=2.*(R.Dot(V)+Length*Feed.Begin);
        const double C2=2.*(V.Dot(V)+R.Dot(Acc)-Feed.Begin*Feed.Begin+Length*A);
        const double C3=3.*(V.Dot(Acc)-Feed.Begin*A);
        const double C4=Acc.Dot(Acc)-A*A;
        auto Slope=[&](double T){return C1+T*(C2+T*(C3+T*C4));};
        double Cuts[4]={0.,H,0.,0.};
        int Count=2;
        auto Insert=[&](double T)
        {
            if (T<=0. || T>=H) return;
            int I=Count++;
            while (I && Cuts[I-1]>T) {Cuts[I]=Cuts[I-1];--I;}
            Cuts[I]=T;
        };
        const double Disc=C3*C3-3.*C4*C2;
        if (Disc>=0.)
        {
            const double Q=-C3-std::copysign(std::sqrt(Disc),C3);
            if (C4!=0.) Insert(Q/(3.*C4));
            if (Q!=0.) Insert(C2/Q);
        }
        double Hi=H;
        for (int I=1;I<Count;++I)
        {
            double Left=Cuts[I-1],Right=Cuts[I];
            if (Slope(Left)<=0. || Slope(Right)>0.) continue;
            for (int J=0;J<36;++J)
            {
                const double Mid=.5*(Left+Right);
                if (Slope(Mid)>0.) Left=Mid; else Right=Mid;
            }
            if (Gap(Right)>1.e-10) {Hi=Right;break;}
        }
        if (Hi==H && EndGap<=1.e-10) return H;
        double Lo=0.;
        for (int I=0;I<42;++I)
        {
            const double Mid=(Lo+Hi)*.5;
            if (Gap(Mid)>0.) Hi=Mid; else Lo=Mid;
        }
        return Lo;
    }

    // Impact uses the actual pre-step lever. The remaining load acts
    // through the midpoint chord and midpoint lever of each rotating body.
    bool Trial(const State& From,const Frame& F,Stroke StrokeIn,Proposal& Out,
        Point ArmA,Point ArmB) const
    {
        using Flex::ContactDetail::Cross;
        Body A=F.A,B=F.B;
        A.OffsetM=ArmA;
        B.OffsetM=ArmB;
        const bool Grounded=F.GroundNormal!=Point{};
        const auto Up=F.GroundNormal;
        const auto Tangent=[&](Point V){return Grounded ? V-Up*Up.Dot(V) : V;};
        A.AccelerationMs2=Tangent(A.AccelerationMs2);
        const Point R=(F.B.Mount.WorldCm-F.A.Mount.WorldCm)*.01;
        const Point V=B.AtPoint()-A.AtPoint();
        const Point Acc=B.AccelerationMs2-A.AccelerationMs2;
        const auto K=[&](Point J){return Tangent(A.Change(J))+B.Change(J);};
        const double D=R.Size(),L=From.Current.PaidM;
        double H=F.Seconds;
        const auto Gap=[&](double T)
        {
            return (R+(V+Acc*(.5*T))*T).Size()-(L-StrokeIn.Travel(T));
        };
        const Point Axis=D>1.e-10 ? R*(1./D) : Point{};
        const double Depart=Axis.Dot(F.B.AtPoint()-F.A.AtPoint())+StrokeIn.Begin;
        bool Free=From.SlackM>1.e-9 || Depart< -1.e-6 || D<=1.e-10;
        if (Free)
        {
            const double Contact=FirstContact(R,V,Acc,L,StrokeIn,Gap);
            if (Contact>=1.e-7) H=Contact;
            else Free=false;
        }
        const double Paid=std::clamp(L-StrokeIn.Travel(H),Motor.MinimumM,From.CapacityM);
        Point Shock{},Smooth{};
        double Work=0.,Impact=0.,Force=0.;
        if (!Free)
        {
            if (D<=1.e-10) return false;
            // Sub-nanometre/second roundoff after a loaded hold is not
            // a second impact. The positional constraint still applies.
            if (Depart>1.e-9)
            {
                const double Inv=Axis.Dot(Tangent(F.A.Change(Axis))+F.B.Change(Axis));
                if (!(Inv>1.e-12)) return false;
                const double Hit=Depart/Inv;
                if (Hit>Motor.CatchLimitNs) return false;
                Shock=Axis*Hit;
                Impact=.5*Hit*Depart;
                Work=StrokeIn.Begin*Hit;
            }
            auto HitVelocity=[&](const Body& Part,Point Mid)
            {
                const auto Spin=Part.SpinChange(Cross(Part.OffsetM,Shock));
                return Shock*Part.InverseKg+Cross(Spin,Mid);
            };
            const Point Pred=R+(V-Tangent(HitVelocity(F.A,ArmA))-HitVelocity(F.B,ArmB)+Acc*(.5*H))*H;
            if (Pred.Size()>Paid+1.e-11)
            {
                // Solve |Pred - h/2 K(J)| = Paid for the smaller tensile
                // impulse. Iterate direction only, avoiding subtraction of
                // near-equal roots and any post-hoc position correction.
                const double Excess=Pred.Dot(Pred)-Paid*Paid;
                Point Final=Pred;
                bool Converged=false;
                for (int I=0;I<10;++I)
                {
                    const auto Mid=R+Final;
                    const double Size=Mid.Size();
                    if (!(Size>1.e-9)) return false;
                    const auto N=Mid*(1./Size),ResponseAxis=K(N);
                    const double Along=Pred.Dot(ResponseAxis);
                    const double Disc=Along*Along-Excess*ResponseAxis.Dot(ResponseAxis);
                    if (!(Along>1.e-14 && Disc>=0.)) return false;
                    const double J=(2.*Excess/H)/(Along+std::sqrt(Disc));
                    Smooth=N*J;
                    const Point Next=Pred-K(Smooth)*(.5*H);
                    Converged=(Next-Final).Size()<1.e-10;
                    Final=Next;
                    if (Converged) break;
                }
                if (!Converged || std::abs(Final.Size()-Paid)>1.e-8) return false;
                Force=Smooth.Size()/H*(D+Paid)/(R+Final).Size();
                Work+=Force*(L-Paid);
            }
        }
        if (!(Force>=0. && Force<=Motor.BrakeN)) return false;
        // The motor pays for increasing shaft kinetic energy, including
        // take-up while the line is unloaded. On reversal or a sudden stop
        // the brake dissipates old spin. No credit is returned to inventory.
        const double Kg=Motor.InertiaKgM2/(Motor.RadiusM*Motor.RadiusM);
        const double FinalRate=StrokeIn.Rate(H);
        const double Spin=.5*Kg*FinalRate*FinalRate;
        const double Kept=std::min(Book.RotorJ,.5*Kg*StrokeIn.Begin*StrokeIn.Begin);
        const double Gain=std::max(0.,Spin-Kept);
        const double Assisted=std::min(Gain,std::max(0.,-Work)*Motor.Efficiency);
        const double Input=std::max(0.,Work)/Motor.Efficiency+(Gain-Assisted);
        const double Accelerating=Kg*std::max(0.,std::abs(FinalRate)-std::abs(StrokeIn.Begin))/H;
        const double MaxRate=std::max(StrokeIn.Begin,StrokeIn.Rate(H));
        const double Pull=Motor.Efficiency*Motor.StallNm/Motor.RadiusM*
            std::max(0.,1.-MaxRate/(Motor.FreeRadS*Motor.RadiusM));
        if (L>Paid && Force+Shock.Size()/H+Accelerating*Motor.Efficiency>Pull) return false;
        if (Input>Motor.PowerW*H || Input>F.AvailableJ) return false;
        Out.Seconds=H;
        Out.A=At(F.A,ArmA,Shock,Smooth,H);
        Out.B=At(F.B,ArmB,Shock*(-1.),Smooth*(-1.),H);
        if (Grounded)
        {
            // A support at rest does no work. Closing impact is instantaneous,
            // so later weight cannot buy an earlier downward ground impulse.
            const double ImpactNs=-Up.Dot(Shock);
            const double SteadyNs=-Up.Dot(Smooth)-Up.Dot(F.A.AccelerationMs2)*H/F.A.InverseKg;
            if (!Flex::ContactDetail::FiniteCm(ImpactNs) || !Flex::ContactDetail::FiniteCm(SteadyNs)) return false;
            Out.GroundLifted=ImpactNs< -1.e-10 || SteadyNs< -1.e-10;
            Out.A.GroundNs=Up*(std::max(0.,ImpactNs)+std::max(0.,SteadyNs));
            Out.A.TravelM=Tangent(Out.A.TravelM);
        }
        Out.PaidM=Paid;
        Out.RateMs=StrokeIn.Rate(H);
        Out.TensionN=Force;
        Out.ShaftNm=Motor.RadiusM*(L>Paid ? Force/Motor.Efficiency+Accelerating : Force);
        Out.RotorJ=Spin;
        Out.InputJ=Input;
        Out.BodyJ=Work-Impact;
        Out.ImpactJ=Impact;
        Out.HeatJ=std::max(0.,Input-Out.BodyJ+(Book.RotorJ-Spin));
        return true;
    }

    bool ResolveStroke(const State& S,const Frame& F,Stroke Feed,Proposal& Out) const
    {
        Point A=F.A.OffsetM,B=F.B.OffsetM;
        // Implicit midpoint rotation preserves offset length. Keep the
        // spatial inertia fixed within the step. The body owner supplies
        // the new principal frame and external effects at the next step.
        for (int I=0;I<10;++I)
        {
            Proposal Next;
            if (!Trial(S,F,Feed,Next,A,B)) return false;
            const Point MidA=(F.A.OffsetM+Next.A.OffsetAfterM)*.5;
            const Point MidB=(F.B.OffsetM+Next.B.OffsetAfterM)*.5;
            if ((MidA-A).Size()+(MidB-B).Size()<1.e-11) {Out=Next;return true;}
            A=MidA; B=MidB;
        }
        return false;
    }
    bool Solve(const State& S,const Frame& F,Stroke Feed,Proposal& Out) const
    {
        if (ResolveStroke(S,F,Feed,Out)) return true;
        if (F.GroundNormal==Point{}) return false;
        // A vertical pull can have zero in-plane mobility. Distinguish
        // separation from stall, without committing a free solution here.
        Frame Free=F;
        Free.GroundNormal={};
        Proposal P;
        if (!ResolveStroke(S,Free,Feed,P) || P.A.TravelM.Dot(F.GroundNormal)<=1.e-12) return false;
        P.GroundLifted=true;
        Out=P;
        return true;
    }
    // Only an all-slack stroke may use this split. The original stroke
    // still owns drum motion and its bill. The two fixed faces do no work
    // except for kinetic energy lost at the inelastic normal impact.
    static bool CrossFloor(const Frame& F,Proposal& P)
    {
        using Flex::ContactDetail::FiniteCm;
        const auto N=F.GroundNormal,M=F.GroundJoin.Normal;
        const double T=F.GroundJoin.Seconds,U=F.Seconds-T;
        if (!(P.Seconds>0. && P.Seconds==F.Seconds) || P.GroundLifted ||
            P.TensionN!=0. || P.A.ImpulseNs!=Point{} || P.B.ImpulseNs!=Point{} ||
            P.A.CatchNs!=Point{} || P.B.CatchNs!=Point{} || P.BodyJ!=0. || P.ImpactJ!=0. ||
            !FiniteCm(M) || M.Z<=0. || std::abs(M.Size()-1.)>1.e-10 ||
            !FiniteCm(T) || T<0. || U<0. || N.Dot(M)<.9961946980917455) return false; // 5 degrees

        const auto V=F.A.VelocityMs,G=F.A.AccelerationMs2;
        const double Old=-G.Dot(N),Next=-G.Dot(M);
        if (!(Old>0. && Next>0.)) return false;
        const auto A=G+N*Old,B=G+M*Next;
        const auto Incoming=V+A*T;
        const double Into=-Incoming.Dot(M);
        if (!(Into>1.e-7)) return false; // convex departure needs free flight
        const auto Outgoing=Incoming+M*Into;
        const auto First=(V+Incoming)*(.5*T);
        const auto Second=(Outgoing+B*(.5*U))*U;
        // Each signed gap is quadratic with one root at the join. Check
        // its slope there and its value at the other end of the leg.
        if (!(Outgoing.Dot(N)>0.) || (T>0. && First.Dot(M)>=0.) ||
            (U>0. && Second.Dot(N)<=0.)) return false;
        const double Mass=1./F.A.InverseKg;
        const auto Impact=M*(Mass*Into);
        const auto Support=N*(Mass*Old*T)+Impact+M*(Mass*Next*U);
        const double Loss=.5*Mass*Into*Into;
        if (!FiniteCm(First) || !FiniteCm(Second) || !FiniteCm(Impact) ||
            !FiniteCm(Support) || !FiniteCm(Loss) || !(Loss>0.)) return false;
        P.A.JoinTravelM=First;
        P.A.TravelM=First+Second;
        P.A.JoinImpactNs=Impact;
        P.A.GroundNs=Support;
        P.BodyJ=-Loss;
        P.ImpactJ=Loss;
        P.HeatJ+=Loss;
        return true;
    }
    Proposal Save(const Frame& F,Proposal P,Response Status,const char* Reason)
    {
        // A release performs no movement and needs no support proof.
        if (Status!=Response::Obstructed && Status!=Response::Overload &&
            F.GroundJoin.Requested() && !CrossFloor(F,P))
        {
            Proposal Refused;
            Refused.Tag=F.Tag;
            Refused.Why="Unproved or separating ground transition";
            return Refused;
        }
        if (P.GroundLifted)
        {
            Proposal Refused;
            Refused.Tag=F.Tag;
            Refused.GroundLifted=true;
            Refused.Why="Ground contact lost. Re-propose free and sweep";
            return Refused;
        }
        P.Status=Status;
        P.Why=Reason;
        P.Tag=F.Tag;
        P.Ticket=++Serial;
        Pending=P;
        return P;
    }
public:
    Drive()=default;
    Drive(const Drive&)=delete;
    Drive& operator=(const Drive&)=delete;

    Result Attach(Line& Rope,const Profile& P)
    {
        const auto& S=Rope.Read();
        if (Bound || Rope.Coupled || S.Mode!=Phase::Latched || !P.Valid() ||
            P.MinimumM>S.Current.PaidM || S.Current.A.Body==S.Current.B.Body)
            return {false,"Requires a fresh latched pair and rated drive"};
        const auto& Source=S.Current.A;
        if (P.Device && (Source.Body!=P.Owner || Source.Component!=P.Device || Source.Generation!=P.Revision))
            return {false,"Assembly changed since launch"};
        Motor=P;
        Bound=Rope.Coupled=true;
        Origin=Book.Tag=S.Current.Tag;
        return {true,"Hold"};
    }

    // Pure proposals as far as bodies, length and energy are concerned.
    // Keep a single pending ticket. Host preflights BOTH body sweeps and
    // energy reservation, then commits and applies in one serialized action.
    Proposal Propose(const Line& Rope,const Frame& F)
    {
        const auto& S=Rope.Read();
        const auto Deny=[](const char* Why){Proposal P;P.Why=Why;return P;};
        if (!Bound || !Rope.Coupled || S.Mode!=Phase::Latched || S.Current.Tag!=Origin ||
            F.Tag.Identity!=Origin.Identity || F.Tag.Route!=Origin.Route || F.Tag.Step<=Origin.Step)
            return Deny("Stale step or released line");
        if (Pending.Ticket || Serial==~Id(0)) return Deny("Pending or exhausted ticket");
        if (!F.PathClear) return Save(F,{},Response::Obstructed,"Release on obstruction");
        if (!F.A.Valid(S.Current.A) || !F.B.Valid(S.Current.B))
            return Deny("Body changed or missing. Invalidate the line");
        if (F.GroundNormal!=Point{} && (!Flex::ContactDetail::FiniteCm(F.GroundNormal) ||
            F.GroundNormal.Z<=0. || std::abs(F.GroundNormal.Size()-1.)>1.e-10 ||
            F.A.Motion!=Mobility::Free || F.A.InvPrincipal!=Point{} || F.A.OmegaRadS!=Point{} ||
            std::abs(F.A.VelocityMs.Dot(F.GroundNormal))>1.e-7))
            return Deny("Recheck ground support, normal and capsule velocity");
        if (Steps(F.Seconds)!=1 || !Flex::ContactDetail::FiniteCm(F.AvailableJ) || F.AvailableJ<0. ||
            (F.Intent!=Command::Wind && F.Intent!=Command::Brake && F.Intent!=Command::PayOut))
            return Deny("Invalid substep, energy or command");

        const double H=F.Seconds;
        if (F.GroundJoin.Requested())
        {
            // Path length bounds chord growth throughout BOTH legs. Support
            // projections cannot increase speed. Include maximum take-up
            // even if this stroke later turns out to be power limited.
            const double Reel=F.Intent==Command::Wind ? Motor.FreeRadS*Motor.RadiusM : 0.;
            const double Reach=H*(F.A.VelocityMs.Size()+.5*H*F.A.AccelerationMs2.Size()+Reel);
            if (F.GroundNormal==Point{} || F.B.Motion!=Mobility::Fixed || !(S.SlackM>Reach+1.e-8))
                return Deny("Ground transition needs stable support and slack throughout");
        }
        const double Rate=Book.RateRadS*Motor.RadiusM;
        const double Advance=Motor.AccelMs2*H;
        const double Paid=S.Current.PaidM;
        const bool Wind=F.Intent==Command::Wind;
        const double Room=Wind ? Paid-Motor.MinimumM : S.CapacityM-Paid;
        const bool Limit=Room<1.e-9;
        Proposal Chosen;
        if (F.Intent!=Command::Brake && !Limit && (!Wind || F.AvailableJ>0.))
        {
            const double FreeSpeed=Motor.FreeRadS*Motor.RadiusM;
            const double Speed=Wind ? (F.WindLimitMs>0. ? std::min(FreeSpeed,F.WindLimitMs) : FreeSpeed) : Motor.DescentMs;
            double Start=std::clamp(Wind ? Rate : -Rate,0.,std::min(Wind ? FreeSpeed : Speed,Room/H));
            // A lower trial speed must not instantly under-run a taut load.
            // Doing so can make every bisection select a vanishing free
            // flight to first contact instead of paying for a loaded step.
            // Keep up to the already achieved closing speed at entry, then
            // decelerate over the stroke. Never accelerate to match a body
            // approaching faster than the reel, or borrow speed from slack.
            double Matched=0.;
            if (Wind && Start>0. && S.SlackM<=1.e-9)
            {
                const Point R=(F.B.Mount.WorldCm-F.A.Mount.WorldCm)*.01;
                const double D=R.Size();
                if (D>1.e-10)
                {
                    const Point Axis=R*(1./D);
                    const double Closing=Axis.Dot(F.A.AtPoint()-F.B.AtPoint());
                    Matched=std::clamp(Closing,0.,Start);
                    // A supported approach can reopen slack during braking.
                    // At recapture, brake excess winding speed BEFORE applying
                    // tension. Otherwise the spindle alone kicks A off the
                    // ground, even when free motion would return within H.
                    // Trial books discarded spin as heat. Never cancel a
                    // separating body's impact or a real steady lift-off.
                    if (F.GroundNormal!=Point{} && F.B.Motion==Mobility::Fixed &&
                        Axis.Dot(F.GroundNormal)>0. && Closing>=0.)
                        Start=Matched;
                }
            }
            const double Max=std::min({Speed,Start+Advance,2.*Room/H-Start});
            auto Try=[&](double EndRate)
            {
                const double Sign=Wind ? 1. : -1.;
                return Solve(S,F,{Sign*std::clamp(EndRate,Matched,Start),Sign*EndRate,H},Chosen);
            };
            // The torque-speed curve and remaining work may impose a
            // lower rate. Never move first and bill a smaller force later.
            double SpeedOut=Max;
            if (!Try(Max))
            {
                double Lo=0.,Hi=Max;
                for (int I=0;I<22;++I)
                {
                    const double Mid=(Lo+Hi)*.5;
                    if (Try(Mid)) Lo=Mid; else Hi=Mid;
                }
                SpeedOut=Lo;
            }
            if (SpeedOut>1.e-7 && std::abs(Paid-Chosen.PaidM)>1.e-12)
            {
                if (std::abs(Paid-Chosen.PaidM)>=Room-1.e-10)
                {
                    Chosen.HeatJ+=Chosen.RotorJ;
                    Chosen.RotorJ=Chosen.RateMs=0.;
                }
                return Save(F,Chosen,Wind ? Response::Winding : Response::Lowering,Wind ? "Winding" : "Paying out");
            }
        }
        if (!Solve(S,F,{0.,0.,H},Chosen))
            return Save(F,{},Response::Overload,"No safe brake solution. Release without a kick");
        if (F.Intent!=Command::Brake)
            return Save(F,Chosen,Limit ? Response::EndStop : Response::Stalled,
                Limit ? "Drum limit" : Wind && !F.AvailableJ ? "No work available" : "Drive stalled. Brake holding");
        return Chosen.TensionN>0. || Chosen.A.CatchNs.Size()>0.
            ? Save(F,Chosen,Response::Hold,"Brake holding") : Save(F,Chosen,Response::Slack,"Unloaded");
    }

    Result Cancel(Stamp Tag,Id Ticket)
    {
        if (!Ticket || Pending.Tag!=Tag || Pending.Ticket!=Ticket) return {false,"Stale cancellation"};
        Pending={};
        return {true,"Discarded"};
    }
    Result Commit(Line& Rope,const Acceptance& Applied)
    {
        const auto& P=Pending;
        if (!P.Ticket || P.Ticket!=Applied.Ticket || P.Tag!=Applied.Tag ||
            !Rope.Coupled || Rope.Read().Mode!=Phase::Latched || Rope.Read().Current.Tag!=Origin)
            return {false,"Stale receipt"};
        // A partial or blocked sweep is not permission to charge the
        // original work. Cancel, then re-solve with the accepted response.
        if (Applied.A!=P.A || Applied.B!=P.B || Applied.DebitJ!=P.InputJ)
            return {false,"Motion or debit changed. Cancel and solve again"};
        if (P.EndsLine())
        {
            const auto Released=Rope.Release(P.Tag);
            if (!Released.Ok) return Released;
            Book.HeatJ+=Book.RotorJ;
            Book.RotorJ=0.;
            Book.Status=P.Status;
            Book.RateRadS=Book.TensionN=Book.LoadFraction=0.;
        }
        else
        {
            Sample Next=Rope.Read().Current;
            Next.Tag=P.Tag;
            Next.A.WorldCm=Next.A.WorldCm+P.A.TravelM*100.;
            Next.B.WorldCm=Next.B.WorldCm+P.B.TravelM*100.;
            const auto Valid=Detail::Check({Next.Tag,Next.A,Next.B,P.PaidM},Rope.Read().CapacityM);
            if (!Valid.Ok) return Valid;
            Book.PhaseRad+=(Next.PaidM-P.PaidM)/Motor.RadiusM;
            Book.RateRadS=P.RateMs/Motor.RadiusM;
            Book.InputJ+=P.InputJ;
            Book.BodyJ+=P.BodyJ;
            Book.RotorJ=P.RotorJ;
            Book.HeatJ+=P.HeatJ;
            Book.ImpactJ+=P.ImpactJ;
            Book.TensionN=P.TensionN;
            Book.LoadFraction=P.TensionN/Motor.BrakeN;
            Book.Status=P.Status;
            Next.PaidM=P.PaidM;
            Rope.BeforeLatch=0;
            Rope.Set(Next,Phase::Latched);
        }
        Origin=Book.Tag=P.Tag;
        Pending={};
        return {true,"Committed"};
    }
    Result Release(Line& Rope,Stamp Tag)
    {
        if (!Bound || Rope.Read().Current.Tag!=Origin) return {false,"Wrong line"};
        const auto Released=Rope.Release(Tag);
        if (Released.Ok)
        {
            Pending={};
            Book.RateRadS=Book.TensionN=Book.LoadFraction=0.;
            Book.HeatJ+=Book.RotorJ;
            Book.RotorJ=0.;
            Book.Tag=Rope.Read().Current.Tag;
            Book.Status=Response::Unavailable;
        }
        return Released;
    }
    const Ledger& Read() const {return Book;}
};
}
