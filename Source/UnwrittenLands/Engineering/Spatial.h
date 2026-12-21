#pragma once

#include "ForgeSwitch.h"
#include <limits>
#include <optional>
#include <variant>

// The host owns the station, access checks and lifetime. No world lookup,
// input, persistence, registration or simulation step occurs here.
// Positions are in the jig's frame (cm), angles in radians, except
// Relation::Tilt and Tooth::Pressure in degrees. Mesh::PhaseError is in tooth pitches.
namespace Ingenuity::Forge::Spatial
{
using Id=std::uint32_t;
using Serial=std::uint64_t;

// Query the displayed layout, including slack belts and chains. A rim
// carries at most one loop. Removal still needs the matching host stamp.
inline Id LoopOn(const Layout& L,Id Wheel)
{
    if (!Wheel || L.Count<0 || L.Count>MaxParts || L.Routes<1 || L.Routes>MaxRoutes) return 0;
    const int Slot=L.Index(Wheel);
    if (Slot<0 || !L.Parts[Slot].Wheel()) return 0;
    Id Found=0;
    for (int I=0;I<L.Routes;++I)
    {
        const auto& Path=L.Paths[I];
        if (Path.Count<2 || Path.Count>6) return 0;
        for (int J=0;J<Path.Count;++J) if (Path.Wheel[J]==Wheel)
        {
            if (Found || !Path.Id || Path.Id<=Wheel || Path.Id>=L.Next) return 0;
            Found=Path.Id;
        }
    }
    return Found;
}

enum class Access { Absent, Pending, Inspect, Edit };
enum class Result { Unavailable, Pending, Available, Preview, Rejected, Cancelled, Committed };
enum class Reason
{
    None, NoStation, AwaitHost, ReadOnly, Busy, Moving, BadState, Stale, NoDraft, Limit,
    UnknownPart, BadGeometry, Collision, Clearance, BadPost, SamePost, Duplicate, PostFull,
    InvalidPath, Slack, WrongKind, Unchanged
};
struct Reply
{
    Result Status=Result::Unavailable;
    Reason Why=Reason::NoStation;
    const char* Detail="Workshop unavailable";
};
inline Reply Reject(Reason Why,const char* Detail) {return {Result::Rejected,Why,Detail};}

// Freshly supplied by the trusted host on EVERY call. Binding is unique
// per live station and editor lease. Rotate on restore, travel or rebind.
// The stamp identifies a view. It is never permission to write.
struct Grant
{
    Serial Installation=0,Binding=0;
    Access Mode=Access::Absent;
};
struct Stamp
{
    Serial Installation=0,Binding=0;
    Id Revision=0,Geometry=0;
    // Turning the handle can change tooth phase without a layout edit.
    double InputJ=0.,HeatJ=0.;
    bool operator==(const Stamp&) const=default;
};
inline Reply Admission(Grant G)
{
    if (G.Mode==Access::Pending) return {Result::Pending,Reason::AwaitHost,"Waiting for workshop"};
    if (!G.Installation || !G.Binding || (G.Mode!=Access::Edit && G.Mode!=Access::Inspect)) return {};
    return {Result::Available,Reason::None,"Available"};
}

inline constexpr std::array Catalog{Kind::Gear,Kind::Shaft,Kind::Bearing,Kind::Crank,Kind::Brake,
    Kind::Flywheel,Kind::Pulley,Kind::Sprocket,Kind::Generator,Kind::Lamp,Kind::Switch,Kind::Motor,Kind::Battery,
    Kind::Drum,Kind::Load,Kind::Limit};

enum class PortKind { Axle, Bore, PitchCircle, BeltRim, ChainRim, Post };
struct Port
{
    Id Owner=0;
    PortKind Type{};
    int Pin=-1;
    Vec CentreCm{},Axis{};
    double RadiusCm=0.,LengthCm=0.;
    int Attached=0; // branch count on this binding post
    bool Accessible=true;
};
struct Ports
{
    std::array<Port,4> Items{};
    int Count=0;
};
inline Ports Geometry(const Layout& L,const Part& P)
{
    Ports Out;
    const auto Axis=P.Axis();
    if (!P.PlateDevice())
        Out.Items[Out.Count++]={P.Id,P.Type==Kind::Shaft ? PortKind::Axle : PortKind::Bore,
            -1,P.Pos,Axis,3.,P.Length};
    if (P.Wheel() || P.Type==Kind::Gear)
    {
        const auto Type=P.Type==Kind::Gear ? PortKind::PitchCircle :
            P.Type==Kind::Pulley ? PortKind::BeltRim : PortKind::ChainRim;
        Out.Items[Out.Count++]={P.Id,Type,-1,P.Pos,Axis,P.Radius,P.Length};
    }
    if (P.Terminal()) for (int Pin=0;Pin<2;++Pin)
    {
        auto& Q=Out.Items[Out.Count++];
        Q={P.Id,PortKind::Post,Pin,P.Post(Pin),Axis*(-1.)};
        for (int W=0;W<L.Wires;++W) Q.Attached+=int(L.Cables[W].Uses(P.Id,Pin));
        Q.Accessible=WireDetail::Accessible(P) && (P.OnStand || P.Pedestal || Q.CentreCm.X>=WireDetail::Plane) && L.Wires<MaxWires;
    }
    return Out;
}

struct Contact
{
    Id Other=0;
    Relation Fit{}; // signed ratio, axial/radial cm, tilt degrees, tooth force limit N
};
struct Highlights
{
    std::array<Contact,MaxParts> Items{};
    int Count=0;
    void From(const Layout& L,const Part& P)
    {
        Count=0;
        for (int I=0;I<L.Count;++I)
        {
            const auto& Other=L.Parts[I];
            if (Other.Id==P.Id) continue;
            const auto R=Compare(P,Other);
            if (R.Status!=State::None) Items[Count++]={Other.Id,R};
        }
    }
};

// A missing quantity has no valid sample. A measured zero stays present.
struct Reading
{
    Id Owner=0;
    double EstimatedKg=0.,ModelInertiaKgM2=0.;
    std::optional<double> RadPerSec,Rpm,LampW,GeneratorA;
    std::optional<double> MotorV,MotorA,MotorNm;
    std::optional<double> BatteryV,BatteryA,StoredJ,ChargePct;
    std::optional<double> HeightM,TensionN,LineMps,LiftJ;
    // Fitted drum only. StartNm and DriveNm are motor-side estimates
    // at rest (positive lifts), not measured running torques. DrumRatio
    // is signed output/input speed. LineW is actual signed force * speed.
    std::optional<double> StartNm,DriveNm,DrumRatio,LineW;
    const char* HoistStatus=nullptr;
};
struct Snapshot
{
    Reply Read{},Write{};
    Stamp Seen{};
    Layout Installed{}; // value copy, includes stable part, loop and cable IDs
    std::array<Reading,MaxParts> BySlot{};
    std::array<std::optional<double>,MaxRoutes> TractionN{};
    const char* DriveReason=nullptr;
    const char* CircuitReason=nullptr;
    bool Turning=false,Overload=false,Overcurrent=false;
    std::optional<double> KineticJ;
    struct Selection
    {
        Reply State{};
        Part Shape{};
        Ports Sockets{};
        Highlights Neighbours{};
        Reading Measures{};
    };
    Selection Inspect(Id Which) const
    {
        Selection Out;
        Out.State=Read;
        if (Read.Status!=Result::Available) return Out;
        const int I=Installed.Index(Which);
        if (!Which || I<0) {Out.State=Reject(Reason::UnknownPart,"Part no longer installed");return Out;}
        Out.Shape=Installed.Parts[I];
        Out.Sockets=Geometry(Installed,Out.Shape);
        Out.Neighbours.From(Installed,Out.Shape);
        Out.Measures=BySlot[I];
        return Out;
    }
};

namespace Detail
{
inline Stamp Mark(Grant G,const Composer& C)
{
    return {G.Installation,G.Binding,C.Revision,C.GeometryRevision,C.Power.InputJ,C.Power.HeatJ};
}
inline Reply Check(Grant G,const Composer& C,const Knife& Blade,bool Writing)
{
    const auto Gate=Admission(G);
    if (Gate.Status!=Result::Available) return Gate;
    const auto& L=C.Built;
    if (!C.Revision || !C.GeometryRevision || !L.Next || L.Count<0 || L.Count>MaxParts ||
        L.Wires<0 || L.Wires>MaxWires || L.Routes<0 || L.Routes>MaxRoutes ||
        C.Past<0 || C.Past>16 || C.Future<0 || C.Future>16)
        return Reject(Reason::BadState,"Invalid station bounds");
    // A move with Id==Next would be interpreted as an insertion by Put.
    // Check the existing host ledger before copying or indexing it.
    Id Pack=0;
    for (int I=0;I<L.Count;++I)
    {
        const auto& P=L.Parts[I];
        if (P.Id>=L.Next || !P.Fits() || L.Index(P.Id)!=I)
            return Reject(Reason::BadState,"Invalid installed part");
        if (P.Type==Kind::Battery)
        {
            if (Pack) return Reject(Reason::BadState,"Multiple batteries on one bench");
            Pack=P.Id;
        }
    }
    if (Pack!=C.Power.CellId || (!Pack && C.Power.StoredJ!=0.) ||
        !Copper::FiniteValue(C.Power.StoredJ) || C.Power.StoredJ<0. || C.Power.StoredJ>Copper::PackDC::CapacityJ)
        return Reject(Reason::BadState,"Check battery identity and stored energy");
    if (!Copper::FiniteValue(C.Power.HeightM) || !Copper::FiniteValue(C.Power.LiftJ) ||
        C.Power.HeightM<0. || C.Power.HeightM>C.Network.Lift.MaxM ||
        std::abs(C.Power.LiftJ-C.Network.Lift.Weight()*C.Power.HeightM)>1.e-7)
        return Reject(Reason::BadState,"Check suspended load and guide");
    for (int W=0;W<L.Wires;++W)
    {
        const auto& Lead=L.Cables[W];
        if (Lead.Stock>Copper::Grade::Heavy || !(Lead.CutCm>0. && Lead.CutCm<=1000.) ||
            !Lead.Id || Lead.Id>=L.Next || Lead.A>=Lead.Id || Lead.B>=Lead.Id ||
            L.Index(Lead.A)<0 || L.Index(Lead.B)<0 || Lead.From<0 || Lead.From>1 || Lead.To<0 || Lead.To>1)
            return Reject(Reason::BadState,"Invalid installed conductor");
    }
    for (int R=0;R<L.Routes;++R)
    {
        const auto& Path=L.Paths[R];
        if (!Path.Id || Path.Id>=L.Next || Path.Count<2 || Path.Count>6)
            return Reject(Reason::BadState,"Invalid installed loop");
        for (int I=0;I<Path.Count;++I)
            if (Path.Wheel[I]>=Path.Id || L.Index(Path.Wheel[I])<0)
                return Reject(Reason::BadState,"Invalid installed rim");
    }
    if (!Writing) return Gate;
    if (C.WaterClock) return {Result::Pending,Reason::Busy,"Close the inlet and wait for the wheel to stop"};
    if (G.Mode!=Access::Edit) return {Result::Unavailable,Reason::ReadOnly,"Inspection only"};
    if (Blade.Pending || C.Holding || C.Draft.Count || C.Lead.A)
        return {Result::Pending,Reason::Busy,"Finish the current operation"};
    if (C.Power.Turning || C.Power.Electric || C.Power.Braking || C.Power.Omega!=0. ||
        C.Power.RotorRadS!=0. || C.Power.Debt!=0.)
        return {Result::Pending,Reason::Moving,"Stop the drive before fitting parts"};
    if (C.Revision==std::numeric_limits<Id>::max() || C.GeometryRevision==std::numeric_limits<Id>::max())
        return Reject(Reason::Limit,"Revision exhausted");
    return Gate;
}
}

inline Snapshot Observe(Grant G,const Composer& C,const Knife& Blade)
{
    Snapshot Out;
    Out.Read=Detail::Check(G,C,Blade,false);
    Out.Write=Detail::Check(G,C,Blade,true);
    if (Out.Read.Status!=Result::Available) return Out;
    Out.Seen=Detail::Mark(G,C);
    Out.Installed=C.Built;
    const auto& N=C.Network;
    const auto& M=C.Power;
    Out.DriveReason=N.Why;
    Out.CircuitReason=N.CircuitStatus;
    Out.Turning=M.Turning;
    Out.Overload=M.Trip;
    Out.Overcurrent=N.Tripped || M.Overcurrent;
    if (M.Overcurrent) Out.CircuitReason=M.CellId ? "Overcurrent   Check battery and wiring" :
        "Over 6 A   Check motor or wiring";
    const auto& D=N.Valid ? N.Motor.Mode(M.Omega,M.RotorRadS,M.StoredJ) : N.Motor;
    if (N.Valid)
    {
        Out.KineticJ=M.Kinetic(N);
        for (int R=0;R<C.Built.Routes;++R)
            if (N.Tracks[R].Engaged) Out.TractionN[R]=M.PullN[R];
    }
    for (int I=0;I<C.Built.Count;++I)
    {
        const auto& P=C.Built.Parts[I];
        auto& V=Out.BySlot[I];
        V.Owner=P.Id;
        V.EstimatedKg=P.Mass();
        V.ModelInertiaKgM2=P.Moment();
        if (P.Type>=Kind::Drum)
        {
            const auto& H=N.Lift;
            V.HoistStatus=!N.Valid ? N.Why : H.Note;
            if (N.Valid && H.Load>=0 && H.MaxM>0.)
            {
                V.HeightM=M.HeightM;
                V.LiftJ=M.LiftJ;
                V.LineMps=M.RotorRadS*H.PerRad;
                V.TensionN=M.TensionN;
                if (H.Drum==I && H.Coupled() && N.Motor.Rotor>=0)
                {
                    V.StartNm=std::abs(H.Reflected(true))+N.OutputDrag;
                    V.DrumRatio=N.Ratios[I];
                    V.LineW=M.TensionN*(*V.LineMps);
                    // Electrical estimate from the cached topology with
                    // zero back EMF, keeping actual generator speed.
                    const auto& Test=N.Motor.Mode(M.Omega,0.,M.StoredJ);
                    const double A=Test.MotorA(M.Omega,0.);
                    const double Cell=Test.CellA(M.Omega,0.);
                    if (A!=0. && !M.Trip && !Out.Overcurrent && std::abs(A)<=Copper::LimitA &&
                        std::abs(Test.InputA(M.Omega,0.))<=Copper::LimitA &&
                        Cell<=Copper::PackDC::ChargeA && Cell>=-Copper::PackDC::DischargeA)
                        V.DriveNm=(H.PerRad>0. ? 1. : -1.)*MotorCircuit::K*A;
                }
                if (H.Coupled())
                    V.HoistStatus=M.Trip ? "Drive tripped" : M.Stalled ? "Stalled under load" :
                        *V.LineMps>0. ? "Raising" : *V.LineMps<0. ? "Lowering" :
                        M.HeightM>=H.MaxM ? "At upper buffer" : M.HeightM>0. ? "Brake holding" : "On bed";
            }
            if (P.Type==Kind::Limit)
                V.HoistStatus=P.BedRoller() ? (H.Bed!=I || H.MaxM<=0. ? "Align roller beside bed" :
                    P.Pressed ? "Bed pressed - open" : "Bed clear - closed") :
                    H.Limit!=I || !H.RollerM ? "Roller out of reach" :
                    P.Pressed ? "Limit pressed - open" : "Limit clear - closed";
        }
        if (P.Type==Kind::Battery && P.Id==M.CellId)
        {
            V.StoredJ=M.StoredJ;
            V.ChargePct=100.*M.StoredJ/Copper::PackDC::CapacityJ;
            if (N.Valid && !M.Trip)
            {
                V.BatteryA=D.CellA(M.Omega,M.RotorRadS);
                V.BatteryV=D.Voltage(2*I,2*I+1,M.Omega,M.RotorRadS);
                // An empty isolated pack indicates cutoff. A live external
                // voltage on its posts is still visible below charging speed.
                if (!M.StoredJ && !V.BatteryV) V.BatteryV=0.;
            }
        }
        if (!N.Valid) continue;
        if (N.Ratios[I]!=0.)
        {
            V.RadPerSec=(N.Output[I] ? M.RotorRadS : M.Omega)*N.Ratios[I];
            V.Rpm=*V.RadPerSec*60./Tau;
            if (P.Type==Kind::Generator && N.Plugged[I] && !Out.Overcurrent)
                V.GeneratorA=D.Gen==I ? D.InputA(M.Omega,M.RotorRadS) : N.Amps[I]*std::abs(M.Omega);
            if (I==N.Motor.Rotor && !Out.Overcurrent)
            {
                V.MotorV=D.Voltage(2*I,2*I+1,M.Omega,M.RotorRadS);
                V.MotorA=D.MotorA(M.Omega,M.RotorRadS);
                V.MotorNm=MotorCircuit::K*(*V.MotorA);
            }
        }
        if (P.Type==Kind::Lamp && !Out.Overcurrent)
            V.LampW=D.Rotor>=0 || D.Cell>=0 ? M.LampPower[I] : N.Lamps[I]*M.Omega*M.Omega;
    }
    return Out;
}

// Post-to-post centreline including both boots. The host substitutes the
// actual rendered span for the middle links, without touching the circuit.
using Polyline=std::array<Vec,WireDetail::Lead::Tip>;
struct Conductor
{
    Reply State{};
    Id Item=0;
    Wire Connection{};
    Polyline PointsCm{};
    double CutCm=0.,SlackCm=0.,Ohms=0.;
    double AreaMM2=0.,DiameterMM=0.;
    std::optional<double> Amps,DropV,LossW;
};
// The Workshop supplies its current rendered span. Standalone callers can
// reconstruct the resting span instead. Both read the circuit after validation.
template<class Geometry>
inline Conductor MeasureLeadWith(Grant G,const Composer& C,const Knife& Blade,Stamp Seen,Id Item,Geometry&& Read)
{
    Conductor Out;
    Out.State=Detail::Check(G,C,Blade,false);
    if (Out.State.Status!=Result::Available) return Out;
    if (Seen!=Detail::Mark(G,C))
    {
        Out.State=Reject(Reason::Stale,"Workshop changed. Inspect again");
        return Out;
    }
    const auto& L=C.Built;
    for (int I=0;I<L.Wires;++I)
    {
        const auto& W=L.Cables[I];
        if (W.Id!=Item) continue;
        const Reply Shape=Read(I,Out.PointsCm,Out.SlackCm);
        if (Shape.Status!=Result::Available) {Out={}; Out.State=Shape; return Out;}
        Out.Item=Item;
        Out.Connection=W;
        Out.CutCm=W.CutCm;
        const auto Stock=Copper::StockFor(W.Stock);
        Out.AreaMM2=Stock.AreaMM2;
        Out.DiameterMM=Stock.DiameterMM;
        Out.Ohms=W.Resistance();
        const auto& Network=C.Network;
        if (Network.Valid && Network.Metered[I] && !C.Power.Overcurrent)
        {
            const auto& D=Network.Motor.Mode(C.Power.Omega,C.Power.RotorRadS,C.Power.StoredJ);
            const double Current=D.Rotor>=0 || D.Cell>=0 ? D.Current(I,C.Power.Omega,C.Power.RotorRadS) :
                Network.LeadAmps[I]*std::abs(C.Power.Omega);
            Out.Amps=Current;
            Out.DropV=Current*Out.Ohms;
            Out.LossW=Current*Current*Out.Ohms;
        }
        return Out;
    }
    Out.State=Reject(Reason::UnknownPart,"Lead no longer installed");
    return Out;
}

inline Conductor MeasureLead(Grant G,const Composer& C,const Knife& Blade,Stamp Seen,Id Item)
{
    return MeasureLeadWith(G,C,Blade,Seen,Item,[&](int I,Polyline& Points,double& Slack)->Reply
    {
        const auto& L=C.Built;
        const auto& W=L.Cables[I];
        WireDetail::Lead Line;
        if (!Line.Set(L.Parts[L.Index(W.A)],L.Parts[L.Index(W.B)],W))
            return Reject(Reason::BadState,"Check installed lead");
        std::copy_n(Line.Path+1,Points.size(),Points.begin());
        Slack=std::max(0.,Line.FreeCm-(Line.P[2]-Line.P[3]).Norm());
        return {Result::Available,Reason::None,"Installed lead"};
    });
}

struct Placement
{
    Part Raw{}; // Make(kind) for new stock, or the inspected part for a move
    bool Grid=false,Angular=false,Surface=false,Magnet=false;
    int Candidate=0;
    bool PreserveDepth=false; // explicit slide keeps axial position despite a nearby gear
};
using Request=std::variant<Placement,Wire,Loop>;
struct Token
{
    Stamp Seen{};
    Serial Sequence=0;
    bool operator==(const Token&) const=default;
};
struct Proposal
{
    Reply State{};
    Token Key{};
    Id Item=0;
    std::optional<Part> Ghost;
    Ports Sockets{};
    Highlights Neighbours{};
    std::array<Id,MaxParts> SnapIds{};
    int SnapCount=0;
    std::optional<WireDetail::Lead> Lead; // points 1..4 are the conductor
    std::optional<double> CableM;
    std::optional<Track> Path; // sample At(cm) in the YZ plane of the first wheel
    double PlaneXcm=0.;
};

inline Reply CheckPosts(const Layout& L,Wire W)
{
    const int A=L.Index(W.A),B=L.Index(W.B);
    if (W.CutCm!=0.) return Reject(Reason::BadGeometry,"Cut a new lead between two posts");
    if (W.Id || !W.A || !W.B || A<0 || B<0)
        return Reject(Reason::UnknownPart,"Select installed endpoints");
    if (W.From<0 || W.From>1 || W.To<0 || W.To>1 ||
        !WireDetail::Accessible(L.Parts[A]) || !WireDetail::Accessible(L.Parts[B]))
        return Reject(Reason::BadPost,"Choose exposed binding posts");
    if (W.A==W.B && W.From==W.To) return Reject(Reason::SamePost,"Select a different post");
    for (int I=0;I<L.Wires;++I)
    {
        const auto& Lead=L.Cables[I];
        const bool One=Lead.Uses(W.A,W.From),Two=Lead.Uses(W.B,W.To);
        if (One && Two) return Reject(Reason::Duplicate,"Posts already joined");
    }
    if (L.Next>=0xfffffffeu || L.Wires==MaxWires) return Reject(Reason::Limit,"Lead limit reached");
    if (!L.WireClear(W)) return Reject(Reason::Clearance,"Route obstructed");
    return {Result::Available,Reason::None,"Compatible"};
}

struct Targets
{
    struct End { Wire Connection{}; Reply Match{}; };
    std::array<End,MaxParts*2> Items{};
    int Count=0;
};
// Compute once per source and layout revision, never per frame.
inline Targets Posts(const Snapshot& S,Id Source,int Pin)
{
    Targets Out;
    if (S.Write.Status!=Result::Available) return Out;
    const auto& L=S.Installed;
    for (int I=0;I<L.Count;++I) if (L.Parts[I].Terminal())
        for (int J=0;J<2;++J)
        {
            const Wire W{0,Source,L.Parts[I].Id,Pin,J};
            Out.Items[Out.Count++]={W,CheckPosts(L,W)};
        }
    return Out;
}

// Host-local scratch, one per binding. Never point the UI at a live
// Composer or its undo history. The UI only receives value results.
class Editor
{
    // Allocate one Editor in host storage, never on a per-hover call stack.
    Composer Scratch{};
    Request Wanted{};
    Token Live{};
    Serial Sequence=0;
    static Reply CheckEdit(Grant G,const Composer& C,const Knife& Blade,Stamp Seen)
    {
        const auto Gate=Detail::Check(G,C,Blade,true);
        if (Gate.Status!=Result::Available) return Gate;
        if (Seen!=Detail::Mark(G,C)) return Reject(Reason::Stale,"Workshop changed. Inspect again");
        return Gate;
    }
    Reply Evaluate(const Placement& Q,const Layout& Next,Proposal& Out,int& Selection)
    {
        const auto& P=Q.Raw;
        if (P.OnStand || P.Pedestal || P.Type>Kind::Limit || Q.Candidate<0 || Q.Candidate>=MaxParts)
            return Reject(Reason::BadGeometry,"Unknown component or snap target");
        const int Old=Next.Index(P.Id);
        if (!P.Id && P.Type==Kind::Battery)
            for (int I=0;I<Next.Count;++I) if (Next.Parts[I].Type==Kind::Battery)
                return Reject(Reason::Limit,"Use one battery on this bench");
        if (P.Id && Old<0) return Reject(Reason::UnknownPart,"Part removed");
        if (P.Id && Next.Parts[Old].Type!=P.Type) return Reject(Reason::WrongKind,"Part type changed");
        if (P.Pressed!=(P.Id && Next.Parts[Old].Pressed))
            return Reject(Reason::WrongKind,"The load operates the limit switch");
        if (!P.Id && (P.Type==Kind::Drum || P.Type==Kind::Load))
            for (int I=0;I<Next.Count;++I) if (Next.Parts[I].Type==P.Type)
                return Reject(Reason::Limit,"One guided hoist per bench");
        if (P.Closed!=(P.Id && Next.Parts[Old].Closed))
            return Reject(Reason::WrongKind,"Use the switch handle");
        if (!P.Id && (Next.Count>=MaxParts || Next.Next>=0xfffffffeu))
            return Reject(Reason::Limit,"Part limit reached");
        // Validate BEFORE rounding or snapping. Surface alignment must
        // never turn a malformed pose into a valid proposal.
        for (double V:{P.Pos.X,P.Pos.Y,P.Pos.Z,P.Yaw,P.Tilt,P.Spin,P.Length,P.Radius,
                       P.Teeth.Module,P.Teeth.Width,P.Teeth.Pressure})
            if (!FlexibleDetail::Finite(V) || std::abs(V)>10000.)
                return Reject(Reason::BadGeometry,"Invalid dimensions or pose");
        if (P.Teeth.Count<20 || P.Teeth.Count>48 || P.Radius<=0. || P.Length<=0.)
            return Reject(Reason::BadGeometry,"Invalid blank");
        Scratch.Built=Next;
        Scratch.Holding=true;
        Scratch.Raw=P;
        Scratch.Grid=Q.Grid; Scratch.Angular=Q.Angular;
        Scratch.Magnet=Q.Magnet; Scratch.Surface=Q.Surface;
        Scratch.Target=Q.Candidate;
        Scratch.PlacePreview(Q.PreserveDepth);
        const auto& G=Scratch.Ghost;
        Out.Ghost=G;
        if (G.Type==Kind::Limit)
            for (int I=0;I<Next.Count;++I)
            {
                const auto& Other=Next.Parts[I];
                if (Other.Type==Kind::Limit && G.Id!=Other.Id && G.BedRoller()==Other.BedRoller())
                    return Reject(Reason::Limit,G.BedRoller() ? "Bed roller already fitted" :
                        "Upper roller fitted. Aim 22 cm right of the bed for the lower stop");
            }
        for (int I=0;I<Next.Count;++I)
            if (Scratch.Contacts[I].Status!=State::None)
                Out.Neighbours.Items[Out.Neighbours.Count++]={Next.Parts[I].Id,Scratch.Contacts[I]};
        Out.SnapCount=Scratch.Candidates;
        std::copy_n(Scratch.CandidateIds.begin(),Out.SnapCount,Out.SnapIds.begin());
        if (Q.Candidate>=std::max(1,Out.SnapCount))
            return Reject(Reason::Stale,"Snap target changed");
        auto Check=G;
        if (!Check.Id) Check.Id=Next.Next;
        if (!Check.Fits()) return Reject(Reason::BadGeometry,"Outside jig or invalid size");
        Out.Sockets=Geometry(Next,Check);
        for (int I=0;I<Out.Neighbours.Count;++I)
        {
            const auto& R=Out.Neighbours.Items[I].Fit;
            if (R.Status==State::Block) return Reject(Reason::Collision,R.Text);
        }
        if (Old>=0)
        {
            const auto& A=Next.Parts[Old];
            if ((G.Pos-A.Pos).Norm()==0. && G.Yaw==A.Yaw && G.Tilt==A.Tilt && G.Spin==A.Spin &&
                G.Teeth.Count==A.Teeth.Count && G.Teeth.Module==A.Teeth.Module && G.Length==A.Length &&
                G.BarrelCm==A.BarrelCm && G.PayloadKg==A.PayloadKg)
                return Reject(Reason::Unchanged,"Part has not moved");
        }
        if (Scratch.Blocked)
        {
            if (Old>=0) for (int I=0;I<Next.Wires;++I)
            {
                const auto& W=Next.Cables[I];
                if (W.A!=P.Id && W.B!=P.Id) continue;
                const auto& A=W.A==P.Id ? G : Next.Parts[Next.Index(W.A)];
                const auto& B=W.B==P.Id ? G : Next.Parts[Next.Index(W.B)];
                WireDetail::Lead Span;
                if (!Span.SetEnds(A,B,W) && Span.TooShort)
                    return Reject(Reason::Slack,"Cable too short. Move closer or fit a longer lead");
            }
            return Reject(Reason::Clearance,"Check wire, belt or chain clearance");
        }
        Selection=Old<0 ? Next.Count : Old;
        Out.Item=Check.Id;
        return {Result::Preview,Reason::None,"Fits locally"};
    }
    static Reply Evaluate(Wire W,const Layout& Next,Proposal& Out,int& Selection)
    {
        const auto Fit=CheckPosts(Next,W);
        if (Fit.Status!=Result::Available) return Fit;
        Selection=Next.Index(W.B);
        WireDetail::Lead Cable;
        if (!Cable.Set(Next.Parts[Next.Index(W.A)],Next.Parts[Selection],W))
            return Reject(Reason::Clearance,"Check post clearance");
        Out.Lead=Cable;
        Out.CableM=.01*Cable.LengthCm();
        Out.Item=Next.Next;
        return {Result::Preview,Reason::None,"Lead fits locally"};
    }
    static Reply Evaluate(Loop L,const Layout& Next,Proposal& Out,int& Selection)
    {
        if (L.Id || L.Count<2 || L.Count>6 || !FlexibleDetail::Finite(L.Rest) || L.Rest<0.)
            return Reject(Reason::InvalidPath,"Select two to six rims and a valid length");
        if (Next.Routes>=MaxRoutes || Next.Next>=0xfffffffeu)
            return Reject(Reason::Limit,"Loop limit reached");
        for (int I=0;I<L.Count;++I)
            if (!L.Wheel[I] || Next.Index(L.Wheel[I])<0) return Reject(Reason::UnknownPart,"Missing wheel");
        for (int I=L.Count;I<6;++I)
            if (L.Wheel[I]) return Reject(Reason::InvalidPath,"Unexpected rim beyond route");
        const auto T=Next.EvaluatePath(L);
        if (!T.Valid) return Reject(Reason::InvalidPath,T.Why);
        Selection=Next.Index(L.Wheel[0]);
        Out.Path=T;
        Out.PlaneXcm=Next.Parts[Selection].Pos.X;
        if (!T.Engaged) return Reject(Reason::Slack,T.Why);
        Out.Item=Next.Next;
        return {Result::Preview,Reason::None,"Loop fits locally"};
    }
    Proposal Resolve(const Layout& Next,int& Selection)
    {
        Proposal Out;
        Out.State=std::visit([&](const auto& Q){return Evaluate(Q,Next,Out,Selection);},Wanted);
        if (Out.State.Status==Result::Preview)
        {
            bool Guide=Out.Ghost && Out.Ghost->Type==Kind::Load;
            for (int I=0;I<Next.Count;++I) Guide|=Next.Parts[I].Type==Kind::Load;
            if (Guide)
            {
                auto Test=Next;
                const auto* Cable=std::get_if<Wire>(&Wanted);
                const bool Fitted=Out.Ghost ? Test.Put(*Out.Ghost) :
                    Cable ? Test.Connect(*Cable) : Test.Fit(std::get<Loop>(Wanted));
                if (!Fitted || !GuidedWinch::FitsTravel(Test))
                    Out.State=Reject(Reason::Clearance,"Clear the lifting path");
            }
        }
        return Out;
    }
public:
    Editor()=default;
    Editor(const Editor&)=delete;
    Editor& operator=(const Editor&)=delete;

    Proposal Preview(Grant G,const Composer& C,const Knife& Blade,Stamp Seen,const Request& Q)
    {
        Proposal Out;
        Live={}; // A failed new preview must not leave an old confirm armed.
        Out.State=CheckEdit(G,C,Blade,Seen);
        if (Out.State.Status!=Result::Available) return Out;
        if (C.Power.HeightM>0. && !std::holds_alternative<Wire>(Q))
        {
            Out.State=Reject(Reason::Busy,"Lower the load before changing the mechanism");
            return Out;
        }
        if (Sequence==std::numeric_limits<Serial>::max())
        {
            Out.State=Reject(Reason::Limit,"Reopen the workshop");
            return Out;
        }
        Wanted=Q;
        int Selection=-1;
        Out=Resolve(C.Built,Selection);
        if (Out.State.Status==Result::Preview) Out.Key=Live={Seen,++Sequence};
        return Out;
    }
    Reply Cancel(Token Key)
    {
        if (!Key.Sequence || Key!=Live) return Reject(Reason::NoDraft,"No matching preview");
        Live={};
        return {Result::Cancelled,Reason::None,"Preview cancelled"};
    }
    // Serialized host only. Recheck fresh access, identity and geometry.
    // Neither a UI-provided transform nor a preview layout is published.
    Reply Commit(Grant G,Composer& C,const Knife& Blade,Token Key)
    {
        if (!Key.Sequence || Key!=Live) return Reject(Reason::NoDraft,"No matching preview");
        Live={};
        const auto Gate=CheckEdit(G,C,Blade,Key.Seen);
        if (Gate.Status!=Result::Available) return Gate;
        auto Next=C.Built;
        int Selection=-1;
        const auto Out=Resolve(Next,Selection);
        if (Out.State.Status!=Result::Preview) return Out.State;
        if (Out.Ghost)
        {
            if (!Next.Put(*Out.Ghost)) return Reject(Reason::Clearance,"Part no longer fits");
        }
        else if (const auto* Cable=std::get_if<Wire>(&Wanted))
        {
            if (!Next.Connect(*Cable)) return Reject(Reason::Clearance,"Lead no longer fits");
        }
        else if (!Next.Fit(std::get<Loop>(Wanted))) return Reject(Reason::Clearance,"Loop no longer fits");
        if (C.Power.HeightM>0. && !std::holds_alternative<Wire>(Wanted))
            return Reject(Reason::Busy,"Lower the load before changing the mechanism");
        C.Change(Next,Selection);
        return {Result::Committed,Reason::None,"Fitted"};
    }
};
}
