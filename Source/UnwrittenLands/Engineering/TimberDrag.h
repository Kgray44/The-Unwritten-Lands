#pragma once
#include "ReelAssembly.h"
#include "../Verdant/Relics/Survivor.h"

// Direct axial haul of a detached 452 only. V6 resolves the original
// event, Tether seats the head and Core certifies a real brace, dry skid
// line and exclusive movement rights. No actor or terrain mutation here.
namespace Ingenuity::Timber
{
namespace SV=Verdant::Relics::Survivor;
using LineV1::End;
using LineV1::Id;
using LineV1::Point;
using LineV1::Stamp;

struct Grip
{
    End Mount;
    double HoldN=0.,CatchNs=0.;
    Id Revision=0;
    bool operator==(const Grip&) const=default;
};
struct Ground
{
    // World cm. An island transforms local metres with yaw, no scale.
    Point OriginCm{},East{1.,0.,0.};
    Id Generation=0,Contact=0;
    double Kg=0.,Static=0.,Sliding=0.,NormalLimitN=0.,MomentLimitNm=0.;
    bool operator==(const Ground&) const=default;
    Point Rotate(Verdant::Relics::Point V) const
    {
        return {East.X*V.X-East.Y*V.Y,East.Y*V.X+East.X*V.Y,V.Z};
    }
};
struct Evidence
{
    // Supplied by the authority for this exact post-plant generation.
    // Terrain veto and sweep cover the entire rigid log, not just the pin.
    Stamp Step;
    Id Event=0,Generation=0,GroundRevision=0,ChuckRevision=0,BraceRevision=0;
    Id Ticket=0;
    double FromM=0.,ToM=0.,DebitJ=0.;
    bool Current=false,Unoccupied=false,Detached=false,PathClear=false;
    bool KeelSupported=false,BodySweep=false,BraceHeld=false,GripSeated=false;
    bool Reserved=false;
};
struct Stroke
{
    LineV1::Proposal Pull{};
    double FromM=0.,ToM=0.,SpeedMs=0.,NormalN=0.,GroundNm=0.;
    double FrictionJ=0.,PotentialJ=0.,KineticJ=0.,BreakawayN=0.;
    double ResidualJ() const {return Pull.BodyJ-FrictionJ-PotentialJ-KineticJ;}
};

class Haul
{
    LineV1::Drive Drum;
    const LineV1::Line* Bound=nullptr;
    SV::Pair Source{};
    Ground Bed{};
    Grip Chuck{},Brace{};
    Reel::Build Parts{};
    double Normal=0.,Across=0.,SlopeN=0.,Distance=0.,Speed=0.,DriveN=0.,LimitN=0.;
    Point Axis{};
    Stroke Pending{};
    static bool Rated(const Grip& G)
    {
        return G.Revision && LineV1::Detail::Valid(G.Mount) &&
            G.HoldN>0. && G.HoldN<=1.e6 && G.CatchNs>0. && G.CatchNs<=1.e5;
    }
    bool Same(const LineV1::Line& Line,const SV::Pair& Pair,const Ground& Site,
              const Grip& A,const Grip& B,const Reel::Build& Kit) const
    {
        const auto& S=Line.Read();
        auto Follow=Chuck;
        Follow.Mount.WorldCm=S.Current.B.WorldCm;
        return Bound==&Line && S.Mode==LineV1::Phase::Latched && S.Current.Tag==Drum.Read().Tag &&
            Source==Pair && Bed==Site && Parts==Kit && Brace==A && Follow==B &&
            S.Current.A==A.Mount && S.Current.B==B.Mount &&
            (B.Mount.WorldCm-Chuck.Mount.WorldCm-Axis*(Distance*100.)).Size()<1.e-5;
    }
public:
    const LineV1::Ledger& Ledger() const {return Drum.Read();}
    double TravelM() const {return Distance;}
    double SpeedMs() const {return Speed;}
    // Pair must come from Survivor::Resolve. This does not install, grant
    // an anchor or reserve work. The axial rule specifically excludes
    // side pulls and a free operator. Those need a coupled body solve.
    bool Bind(LineV1::Line& Line,const SV::Pair& Pair,const Ground& Site,
              const Grip& A,const Grip& B,const Reel::Build& Kit)
    {
        const auto& E=Pair.Fallen;
        const auto& Pose=E.Bed.Pose;
        const auto& S=Line.Read();
        // LocalCm is the measured nose, not the pads. Tether independently
        // verifies all four shoe stations behind it and inside BoreDepth.
        const auto& P=B.Mount.LocalCm;
        if (Bound || E.Id!=SV::MapleLog || E.Code!=Verdant::Relics::Hollow ||
            Pair.Standing.Id!=E.Neighbour || E.Neighbour==E.Id || !E.Token || Pair.Generation<=E.Token ||
            E.Digest!=0x845b1ddbu || E.Producer!=0x54530107 || E.Snapshot!=0x7a44f0a524e30890ull ||
            E.Past.Stage!=Verdant::Relics::Phase::Weathered || !(E.Past.Decay>=.22 && E.Past.Decay<.47) ||
            E.RootPit || !E.Bed.Count || E.Bed.Count>E.Bed.Holds.size() ||
            Site.Generation!=Pair.Generation || !Site.Contact || !Rated(A) || !Rated(B) ||
            B.Mount.Body!=E.Id || B.Mount.Component!=E.Code || B.Mount.Generation!=Pair.Generation ||
            S.Current.A!=A.Mount || S.Current.B!=B.Mount || !(P.X>=0. && P.X<=100.) ||
            std::abs(P.Y)>.001 || std::abs(P.Z-100.*Verdant::Arbor::Blowdown::BoreZ)>.001 ||
            !LineV1::Detail::WorldPoint(Site.OriginCm) || !Flex::ContactDetail::FiniteCm(Site.East) ||
            std::abs(Site.East.Z)>1.e-10 || std::abs(Site.East.Size()-1.)>1.e-10 ||
            !(Site.Kg>0. && Site.Kg<=1.e5 && Site.Static>=Site.Sliding && Site.Static<=2. &&
              Site.Sliding>0. && Site.NormalLimitN>0. && Site.NormalLimitN<=1.e7 &&
              Site.MomentLimitNm>0. && Site.MomentLimitNm<=1.e7)) return false;
        Axis=Site.Rotate(Pose.Forward)*(-1.);
        const auto Up=Site.Rotate(Pose.Up),Side=Site.Rotate(Pose.Side);
        const auto Pin=Site.OriginCm+Site.Rotate(Pose.At(.01*P.X,.01*P.Y,.01*P.Z))*100.;
        const auto Span=A.Mount.WorldCm-B.Mount.WorldCm;
        if (!(std::abs(Axis.Size()-1.)<1.e-9 && Up.Z>.95 && std::abs(Up.Size()-1.)<1.e-9 &&
            (Flex::ContactDetail::Cross(Up,Axis)+Side).Size()<1.e-9 &&
            std::abs(Axis.Dot(Up))<1.e-9 && (Pin-B.Mount.WorldCm).Size()<1.e-5 &&
            Span.Size()>1. && (Span-Axis*Span.Size()).Size()<1.e-5)) return false;
        for (const auto& K:E.Keel)
            if (!(K.RadiusM>0. && K.ClearanceM>=-.050 && K.ClearanceM<=-.011)) return false;
        const double Weight=Site.Kg*9.80665;
        Normal=Weight*Up.Z;
        Across=Weight*Side.Z;
        SlopeN=Weight*Axis.Z;
        // A lateral ground reaction retains the heading. Keep the full
        // friction cone and require a passive stop even on a downgrade.
        if (Normal>Site.NormalLimitN || std::hypot(Across,SlopeN)>=Site.Sliding*Normal) return false;
        const auto R=Reel::Inspect(Reel::Field(),Kit);
        if (R.State!=Reel::Result::Ready || S.CapacityM>R.ReachM+1.e-8 || !Drum.Attach(Line,R.Motor).Ok)
            return false;
        DriveN=R.DriveN;
        LimitN=std::min({A.HoldN,B.HoldN,R.Motor.BrakeN});
        Source=Pair; Bed=Site; Brace=A; Chuck=B; Parts=Kit; Bound=&Line;
        return true;
    }
    bool Cancel(Stamp Tag,Id Ticket)
    {
        if (!Drum.Cancel(Tag,Ticket).Ok) return false;
        Pending={};
        return true;
    }
    // See the resulting endpoints before requesting any right to move.
    // No free translation from visual sag or an arbitrary target delta.
    std::optional<Stroke> Propose(const LineV1::Line& Line,Stamp Step,const SV::Pair& Pair,
            const Ground& Site,const Grip& A,const Grip& B,const Reel::Build& Kit,
            LineV1::Command Intent,double Seconds,double ReservedJ)
    {
        if (Pending.Pull.Ticket || !Same(Line,Pair,Site,A,B,Kit) || LineV1::Steps(Seconds)!=1 ||
            !(ReservedJ>=0. && ReservedJ<=Kit.EnergyJ)) return {};
        const bool Pulling=Intent==LineV1::Command::Wind && Line.Read().SlackM<=1.e-9 && ReservedJ>0.;
        const auto Drag=[&](double Mu)
        {
            const double Limit=Mu*Normal;
            return std::sqrt(Limit*Limit-Across*Across);
        };
        const bool Rest=Speed<=1.e-9;
        const double Breakaway=Rest && Pulling ? Drag(Bed.Static)+SlopeN : 0.;
        // At rest the soil balances only the force the motor can exert.
        // At incipient slip it reaches the static limit at zero travel.
        // The moving stroke pays kinetic friction, never both.
        if (std::min(Breakaway,DriveN)>LimitN) return {};
        const bool Stall=Breakaway>0. && Breakaway>=DriveN;
        double Oppose=Stall ? DriveN : Drag(Bed.Sliding)+SlopeN;
        if (!Pulling && Rest) Oppose=0.;
        // Never use sliding friction to accelerate the body backwards.
        const double Dt=Speed>1.e-9 && Oppose>0. ?
            std::min(Seconds,std::max(1.e-6,Speed*Bed.Kg/Oppose)) : Seconds;
        if (!Pulling && Speed>0.) Oppose=std::min(Oppose,Speed*Bed.Kg/Dt);
        LineV1::Frame F{};
        F.Tag=Step; F.AvailableJ=ReservedJ; F.Intent=Intent; F.Seconds=Dt; F.PathClear=true;
        F.A.Mount=A.Mount; F.A.Motion=LineV1::Mobility::Fixed;
        F.B.Mount=B.Mount; F.B.Motion=LineV1::Mobility::Free;
        F.B.InverseKg=1./Bed.Kg;
        F.B.VelocityMs=Axis*Speed;
        F.B.AccelerationMs2=Axis*(-Oppose/Bed.Kg);
        const auto P=Drum.Propose(Line,F);
        if (!P.Ticket) return {};
        auto Refuse=[&]() -> std::optional<Stroke> {Cancel(P.Tag,P.Ticket);return {};};
        if (P.EndsLine() || P.Seconds<=0. || P.TensionN>LimitN+1.e-6 ||
            P.B.CatchNs.Size()>std::min(Brace.CatchNs,Chuck.CatchNs)) return Refuse();
        const double Move=P.B.TravelM.Dot(Axis);
        const double End=Speed+(P.B.ImpulseNs.Dot(Axis)-Oppose*P.Seconds)/Bed.Kg;
        if (Stall && (P.TensionN>DriveN+1.e-6 || P.InputJ!=0. || Move>1.e-10)) return Refuse();
        if (!(Move>=-1.e-10 && End>=-1.e-8 && (P.B.TravelM-Axis*Move).Size()<1.e-9)) return Refuse();
        Stroke Q;
        Q.Pull=P; Q.FromM=Distance; Q.ToM=Distance+std::max(0.,Move);
        Q.SpeedMs=End>1.e-8 ? End : 0.;
        Q.NormalN=Normal;
        Q.BreakawayN=Breakaway;
        const double FloorN=std::max(std::abs(Oppose-SlopeN),std::abs(std::min(Breakaway,DriveN)-SlopeN));
        Q.GroundNm=std::hypot(FloorN,Across)*Verdant::Arbor::Blowdown::BoreZ;
        Q.FrictionJ=std::max(0.,Oppose-SlopeN)*std::max(0.,Move);
        Q.PotentialJ=SlopeN*std::max(0.,Move);
        Q.KineticJ=.5*Bed.Kg*(Q.SpeedMs*Q.SpeedMs-Speed*Speed);
        if (!(Q.GroundNm<=Site.MomentLimitNm && std::abs(Q.ResidualJ())<1.e-6)) return Refuse();
        Pending=Q;
        return Q;
    }
    // Core serializes approval of both body sweeps, the exact Kit debit
    // and the single post-edit pose. Caller applies accepted outputs once,
    // with no intervening world changes. Rejects leave the ticket cancellable.
    bool Commit(LineV1::Line& Line,const SV::Pair& Pair,const Ground& Site,const Grip& A,const Grip& B,
                const Reel::Build& Kit,const LineV1::Acceptance& Applied,const Evidence& Proof)
    {
        const auto& Q=Pending;
        if (!Q.Pull.Ticket || !Same(Line,Pair,Site,A,B,Kit) || Proof.Step!=Q.Pull.Tag ||
            Proof.Ticket!=Q.Pull.Ticket || Proof.DebitJ!=Q.Pull.InputJ ||
            Proof.Event!=Source.Fallen.Id || Proof.Generation!=Source.Generation ||
            Proof.GroundRevision!=Bed.Contact || Proof.ChuckRevision!=Chuck.Revision ||
            Proof.BraceRevision!=Brace.Revision || Proof.FromM!=Q.FromM || Proof.ToM!=Q.ToM ||
            !Proof.Current || !Proof.Unoccupied || !Proof.Detached || !Proof.PathClear ||
            !Proof.KeelSupported || !Proof.BodySweep || !Proof.BraceHeld || !Proof.GripSeated ||
            !Proof.Reserved || !Drum.Commit(Line,Applied).Ok) return false;
        Parts.EnergyJ-=Q.Pull.InputJ;
        Distance=Q.ToM; Speed=Q.SpeedMs;
        Pending={};
        return true;
    }
    // The body owner retains speed for its stopping sweep on release.
    bool Release(LineV1::Line& Line,Stamp Tag)
    {
        if (Bound!=&Line || !Drum.Release(Line,Tag).Ok) return false;
        Bound=nullptr; Pending={};
        return true;
    }
};
}
