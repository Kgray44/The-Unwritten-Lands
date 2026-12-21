#pragma once
#include "WorkshopHands.h"

namespace WayfinderII::Jig
{
// One row of component silhouettes above the lower edge of the local view.
// Coordinates are viewport pixels. Draw and pointer pick share the same cells.
struct TrayLayout
{
    static constexpr int Count=int(Model::Catalog.size());
    double Left,Top,Cell;
    static TrayLayout Fit(double Width,double Height,double Scale)
    {
        const double Unit=(std::min)({Width/(Count+1.),Height/6.,70.*Scale});
        if (!(Unit>=28.) || !std::isfinite(Width+Height+Scale)) return {};
        return {(Width-Count*Unit)*.5,Height-1.9*Unit,Unit};
    }
    int Hit(double X,double Y) const
    {
        if (!(Cell>0. && X>=Left && X<Left+Count*Cell && Y>=Top && Y<Top+Cell)) return -1;
        const int I=int((X-Left)/Cell);
        return I<Count ? I : -1;
    }
};

// Original profile marks, not an engineering drawing. The full-size ghost
// comes from the station, with its actual dimensions and connection points.
template<class Stroke>
void Silhouette(Kind Type,Stroke Line)
{
    auto Ring=[&](double X,double Y,double R,int N=12){
        for (int I=0;I<N;++I)
        {
            const double A=Tau*I/N,B=Tau*(I+1)/N;
            Line(X+R*std::cos(A),Y+R*std::sin(A),X+R*std::cos(B),Y+R*std::sin(B));
        }
    };
    auto Spokes=[&](int N,double R,double L){
        for (int I=0;I<N;++I)
        {
            const auto X=std::cos(Tau*I/N),Y=std::sin(Tau*I/N);
            Line(X*R,Y*R,X*L,Y*L);
        }
    };
    switch (Type)
    {
    case Kind::Gear: Ring(0,0,12); Ring(0,0,4,8); Spokes(12,12,16); break;
    case Kind::Shaft:
        Ring(-11,9,4,8); Line(-14,6,8,-13); Line(-8,12,14,-7);
        Line(8,-13,12,-13); Line(12,-13,15,-10); Line(15,-10,14,-7); break;
    case Kind::Bearing:
        Ring(0,-3,10); Ring(0,-3,4,8); Line(-10,-3,-14,10); Line(10,-3,14,10);
        Line(-16,10,16,10); Line(-16,14,16,14); break;
    case Kind::Crank:
        Ring(-8,7,6); Line(-4,2,6,-11); Line(-2,7,10,-8);
        Line(6,-11,14,-11); Line(10,-8,14,-8); Line(14,-11,14,-8); break;
    case Kind::Brake:
        Ring(0,0,9); Line(-14,-8,-14,8); Line(-14,8,-10,12);
        Line(14,-8,14,8); Line(14,8,10,12); Line(-14,-8,-10,-12); Line(14,-8,10,-12); break;
    case Kind::Flywheel: Ring(0,0,16,20); Ring(0,0,12); Ring(0,0,3,8); Spokes(6,3,12); break;
    case Kind::Pulley:
        Ring(0,1,12); Ring(0,1,4,8); Line(-12,-10,12,-10);
        Line(-12,-15,12,-15); Line(-15,-15,-15,0); Line(15,-15,15,0); break;
    case Kind::Sprocket: Ring(0,0,10); Ring(0,0,4,8); Spokes(8,10,16); break;
    case Kind::Generator:
        Ring(0,0,14,16); Line(-9,2,-4,-5); Line(-4,-5,4,5); Line(4,5,9,-2);
        Line(-7,12,-7,17); Line(7,12,7,17); break;
    case Kind::Motor:
        // Wound housing with an M, two fixed posts and a projecting shaft.
        Ring(-2,0,13,20);
        Line(-8,6,-8,-6); Line(-8,-6,-2,1); Line(-2,1,4,-6); Line(4,-6,4,6);
        Line(11,-2,17,-2); Line(17,-2,17,2); Line(17,2,11,2);
        Line(-7,12,-7,16); Line(3,12,3,16); break;
    case Kind::Lamp:
        Ring(0,-5,10); Line(-5,4,-4,10); Line(5,4,4,10);
        Line(-5,10,5,10); Line(-4,14,4,14); Line(-4,-6,0,-2); Line(0,-2,4,-6); break;
    case Kind::Battery:
        // Raised posts and polarity cut into a rectangular cell case.
        Line(-15,-9,15,-9); Line(15,-9,15,12); Line(15,12,-15,12); Line(-15,12,-15,-9);
        for (int X:{-8,8})
        {
            Line(X-3,-9,X-3,-14); Line(X-3,-14,X+3,-14); Line(X+3,-14,X+3,-9);
            Line(X-4,1,X+4,1);
        }
        Line(-8,-3,-8,5); break;
    case Kind::Drum:
        // Two cheeks, wound line and a hanging eye.
        for (int X:{-12,12}) Line(X,-14,X,10);
        Line(-12,-10,12,-10); Line(-12,6,12,6);
        for (int X=-11;X<10;X+=5) Line(X,-10,X+3,6);
        Line(8,6,8,11); Ring(8,14,3,8); break;
    case Kind::Load:
        Line(0,-17,0,-9); Ring(0,-6,3,8);
        Line(-14,0,14,0); Line(-14,0,-14,14);
        Line(14,0,14,14); Line(-14,14,14,14);
        Line(-10,0,10,14); Line(10,0,-10,14);
        Line(-8,0,0,-4); Line(8,0,0,-4); break;
    case Kind::Limit:
        Ring(9,-12,4,10); Line(6,-9,-10,0);
        Line(-14,0,14,0); Line(-14,0,-14,10); Line(14,0,14,10); Line(-14,10,14,10);
        Line(-8,10,-8,16); Line(8,10,8,16); break;
    case Kind::Switch:
        Ring(-11,5,3,8); Ring(11,5,3,8); Line(-9,3,9,-10);
        Line(-16,5,-14,5); Line(14,5,16,5); break;
    }
}

// A present zero is a measurement. Missing or non-finite samples stay blank.
inline const Model::Reading* MotorReading(const Model::Snapshot& S,Model::Id Id)
{
    if (!Id || S.Read.Status!=Model::Result::Available) return nullptr;
    const int I=S.Installed.Index(Id);
    return I>=0 && S.Installed.Parts[I].Type==Kind::Motor && S.BySlot[I].Owner==Id ?
        &S.BySlot[I] : nullptr;
}

// Keep the wired rotor in view while the player operates a control.
// Reacquire from this frame, since a switch changes the live readings.
inline const Model::Reading* ControlMotorReading(const Model::Snapshot& S)
{
    if (!S.Turning || S.Overload || S.Overcurrent || S.Read.Status!=Model::Result::Available ||
        S.Installed.Count>MaxParts) return nullptr;
    const Model::Reading* Active=nullptr;
    for (int I=0;I<S.Installed.Count;++I)
    {
        const auto& P=S.Installed.Parts[I];
        const auto& Value=S.BySlot[I];
        if (P.Type!=Kind::Motor || !Value.MotorA || !Value.Rpm) continue;
        if (Active || !P.Id || Value.Owner!=P.Id) return nullptr;
        Active=&Value;
    }
    return Active;
}

// Borrow only this frame's installed reading. The tray, selection and
// history never keep charge or map it by slot across a topology change.
inline const Model::Reading* BatteryReading(const Model::Snapshot& S,Model::Id Id)
{
    if (!Id || S.Read.Status!=Model::Result::Available) return nullptr;
    const int I=S.Installed.Index(Id);
    return I>=0 && S.Installed.Parts[I].Type==Kind::Battery && S.BySlot[I].Owner==Id ?
        &S.BySlot[I] : nullptr;
}

inline const Model::Reading* ActiveBattery(const Model::Snapshot& S)
{
    if (S.Overload || S.Overcurrent || S.Read.Status!=Model::Result::Available ||
        S.Installed.Count>MaxParts) return nullptr;
    const Model::Reading* Active=nullptr;
    for (int I=0;I<S.Installed.Count;++I)
    {
        const auto& P=S.Installed.Parts[I];
        if (P.Type!=Kind::Battery) continue;
        const auto& V=S.BySlot[I];
        if (Active || !P.Id || P.Id!=V.Owner || !V.BatteryA ||
            !std::isfinite(*V.BatteryA) || *V.BatteryA==0.) return nullptr;
        Active=&V;
    }
    return Active;
}

inline bool BatterySupplying(const Model::Snapshot& S)
{
    const auto* Active=S.Turning ? nullptr : ActiveBattery(S);
    return Active && *Active->BatteryA<0.;
}

inline std::optional<double> ConvertedWatts(const Model::Reading& V)
{
    if (V.MotorNm && V.RadPerSec)
    {
        const double Power=*V.MotorNm * *V.RadPerSec;
        if (std::isfinite(Power)) return Power;
    }
    return {};
}

class PartsTray
{
    int Focus=0;
    struct Pick { Model::Stamp Seen; int Index; };
    std::optional<Pick> Held;
public:
    int Selection() const { return Focus; }
    void Refresh(const Model::Snapshot& S)
    {
        if (Held && (Held->Seen!=S.Seen || !Available(S))) Cancel();
    }
    static bool Available(const Model::Snapshot& S)
    {
        return S.Read.Status==Model::Result::Available && S.Write.Status==Model::Result::Available &&
            S.Installed.Count<MaxParts && S.Installed.Next<0xfffffffeu;
    }
    void Cancel() { Held.reset(); }
    void Select(int Index)
    {
        if (Index!=Focus) Cancel();
        Focus=Index>=0 && Index<TrayLayout::Count ? Index : -1;
    }
    void Step(int Direction)
    {
        if (Direction==1 || Direction==-1)
            Select(Focus<0 ? 0 : (Focus+Direction+TrayLayout::Count)%TrayLayout::Count);
    }
    void Press(const Model::Snapshot& S)
    {
        Cancel();
        if (Available(S) && Focus>=0 && Focus<TrayLayout::Count) Held=Pick{S.Seen,Focus};
    }
    std::optional<Model::Placement> Release(const Model::Snapshot& S)
    {
        const auto Start=Held;
        Cancel();
        if (!Start || Start->Index!=Focus || !Available(S) || Start->Seen!=S.Seen) return {};
        return Model::Placement{Make(Model::Catalog[Focus])};
    }
};

enum class Adjustment { Depth, Yaw, Tilt, Spin, Size, Module, Grid, Angles, Surface, Magnet, Target };

inline Adjustment FirstAxis(Kind K)
{
    return K==Kind::Drum || K==Kind::Load ? Adjustment::Size : K==Kind::Limit ? Adjustment::Magnet : Adjustment::Spin;
}

struct WinchStock
{
    int Teeth=0;
    bool Shaft=false;
    std::optional<Vec> Bearing;
};

// One local object carried from the tray. Keep the unrounded pose distinct
// from the magnetic proposal. Never edit a host layout or infer engagement.
class CarriedPart
{
    Model::Placement Draft{};
    Model::Stamp Seen{};
    Model::Proposal Trial{};
    Model::Id Chosen=0;
    std::optional<Grip> Anchor;
    std::optional<Vec> BearingGuide;
    bool Holding=false,Aimed=false,Free=false,ManualDepth=false;
    static bool HubPart(const Part& P)
    {
        return P.Type!=Kind::Shaft && !P.PlateDevice();
    }
    static bool HasShaft(const Layout& L)
    {
        for (int I=0;I<L.Count;++I) if (L.Parts[I].Type==Kind::Shaft) return true;
        return false;
    }
    // A stock hub often lands on the pulley already keyed to this shaft.
    // Find a nearby space between faces on the same axle. Keep the user's
    // original point separate, and require a fresh host token for the fit.
    template<class Station>
    void SeatStock(const Model::Snapshot& S,Station& Host)
    {
        if (ManualDepth || Anchor || !Draft.Magnet || Draft.Surface || Draft.Grid || !Trial.Ghost ||
            !HubPart(Draft.Raw) ||
            (Trial.State.Why!=Model::Reason::Collision && Trial.State.Why!=Model::Reason::Clearance) ||
            Draft.Candidate<0 || Draft.Candidate>=Trial.SnapCount) return;
        const auto& L=S.Installed;
        const int J=L.Index(Trial.SnapIds[Draft.Candidate]);
        if (J<0 || L.Parts[J].Type!=Kind::Shaft) return;
        const auto& Shaft=L.Parts[J];
        const auto Axis=Shaft.Axis();
        const auto Hub=*Trial.Ghost;
        const double Limit=.5*(Shaft.Length-Hub.Length);
        double Best=1.e9;
        auto Request=Draft;
        auto Try=[&](double Offset)
        {
            if (std::abs(Offset)>Limit) return;
            auto P=Hub;
            P.Pos=Shaft.Pos+Axis*Offset;
            const double Shift=(P.Pos-Hub.Pos).Norm();
            if (Shift>=Best || !Compare(P,Shaft).Connected()) return;
            auto Check=L;
            if (!Check.Put(P)) return;
            Best=Shift;
            Request.Raw.Pos=P.Pos;
        };
        Try(-Limit);
        Try(Limit);
        for (int I=0;I<L.Count;++I)
        {
            if (I==J) continue;
            const auto& Other=L.Parts[I];
            const double Centre=Axis.Dot(Other.Pos-Shaft.Pos);
            const double Gap=.5*(Other.Length+Hub.Length)+1.;
            Try(Centre-Gap);
            Try(Centre+Gap);
        }
        if (Best>=1.e9) return;
        auto Offer=Host.Preview(Seen,Request);
        if (Offer.State.Status==Model::Result::Preview && Offer.Ghost && Offer.Key.Sequence &&
            Request.Candidate<Offer.SnapCount && Offer.SnapIds[Request.Candidate]==Shaft.Id &&
            (Offer.Ghost->Pos-Request.Raw.Pos).Norm()<.001)
        {
            Trial=Offer;
            Trial.State.Detail="Free space on shaft. Alt + wheel changes depth";
            return;
        }
        if (Offer.Key.Sequence) Host.Cancel(Offer.Key);
        Trial=Host.Preview(Seen,Draft);
    }
    template<class Station>
    void DropTrial(Station& Host)
    {
        if (Trial.Key.Sequence) Host.Cancel(Trial.Key);
        Trial={};
    }
    template<class Station>
    bool AccessNow(const Model::Snapshot& S,Station& Host)
    {
        if (Holding && Seen==S.Seen && S.Write.Status==Model::Result::Available &&
            S.Read.Status==Model::Result::Available &&
            (Anchor ? S.Installed.Index(Anchor->Start.Id)>=0 : PartsTray::Available(S))) return true;
        Cancel(Host);
        return false;
    }
    template<class Station>
    Model::Reply Fit(const Model::Snapshot& S,Station& Host)
    {
        DropTrial(Host);
        if (Free)
        {
            Trial=Host.Preview(Seen,Settings());
            return Trial.State;
        }
        Trial=Host.Preview(Seen,Draft);
        // The host orders nearby parts anew on each pose. Preserve a deliberate
        // selection by component ID even when another rim enters the set.
        if (Chosen)
        {
            int Slot=0;
            while (Slot<Trial.SnapCount && Trial.SnapIds[Slot]!=Chosen) ++Slot;
            if (Slot==Trial.SnapCount)
            {
                if (Trial.Key.Sequence) Host.Cancel(Trial.Key);
                Trial.Key={};
                Trial.Ghost.reset();
                if (Trial.State.Status==Model::Result::Preview || Trial.State.Status==Model::Result::Rejected)
                    Trial.State=Model::Reject(Model::Reason::Stale,"Target lost. Choose another or turn off snap");
            }
            else if (Draft.Candidate!=Slot)
            {
                Draft.Candidate=Slot;
                DropTrial(Host);
                Trial=Host.Preview(Seen,Draft);
            }
        }
        SeatStock(S,Host);
        return Trial.State;
    }
public:
    template<class Station>
    void Cancel(Station& Host)
    {
        DropTrial(Host);
        Draft={};
        Seen={};
        Chosen=0;
        Anchor.reset();
        BearingGuide.reset();
        Holding=Aimed=Free=ManualDepth=false;
    }
    template<class Station>
    bool Lift(const Model::Snapshot& S,Station& Host,PartsTray& Tray,WinchStock Suggested={})
    {
        const auto PartToLift=Tray.Release(S);
        if (!PartToLift) return false;
        Cancel(Host);
        Draft=*PartToLift;
        // An explicit guide can suggest a loose blank. No selection, target,
        // seating, tooth phase, or confirmation is supplied by the guide.
        const int SuggestedTeeth=Suggested.Teeth;
        if (Draft.Raw.Type==Kind::Gear && (SuggestedTeeth==20 || SuggestedTeeth==40))
        {
            Draft.Raw=Make(Kind::Gear,SuggestedTeeth);
            Draft.Raw.Pos.X=26.;
        }
        if (Draft.Raw.Type==Kind::Bearing) BearingGuide=Suggested.Bearing;
        Draft.Magnet=(Suggested.Shaft && Draft.Raw.Type==Kind::Shaft) || Draft.Raw.Type==Kind::Load || Draft.Raw.Type==Kind::Limit ||
            Draft.Raw.Type==Kind::Crank || Draft.Raw.Type==Kind::Flywheel ||
            (HubPart(Draft.Raw) && HasShaft(S.Installed));
        Seen=S.Seen;
        Holding=true;
        Trial.State={Model::Result::Available,Model::Reason::None,"Aim at the jig"};
        return true;
    }
    template<class Station>
    bool Take(const Model::Snapshot& S,Station& Host,const Grip& Origin)
    {
        if (Origin.Seen!=S.Seen || S.Write.Status!=Model::Result::Available ||
            !Host.Visible(Origin.Start.Id)) return false;
        Cancel(Host);
        Anchor=Origin;
        Draft.Raw=Origin.Start;
        if (HubPart(Draft.Raw))
            for (int I=0;I<S.Installed.Count;++I)
            {
                const auto& Axle=S.Installed.Parts[I];
                if (Axle.Type==Kind::Shaft && Compare(Draft.Raw,Axle).Connected()) Draft.Magnet=true;
            }
        Seen=Origin.Seen;
        Holding=true;
        return true;
    }
    Model::Id Moving() const { return Anchor ? Anchor->Start.Id : 0; }
    bool GuidedBearing() const {return BearingGuide.has_value() && Draft.Magnet && !Draft.Grid && !Free;}
    bool Unguided() const { return Free; }
    template<class Station>
    Model::Reply Aim(const Model::Snapshot& S,Station& Host,Sight Ray,bool Bypass=false)
    {
        if (!AccessNow(S,Host)) return Model::Reject(Model::Reason::Stale,"Select the part again");
        auto Point=Ray.AtDepth(Draft.Raw.Pos.X);
        if (Anchor)
        {
            const auto& P=Draft.Raw;
            const auto& Start=Anchor->Start;
            const auto Moved=Anchor->Move(S,Ray,P.Pos.X-Start.Pos.X,P.Yaw-Start.Yaw,
                P.Tilt-Start.Tilt,P.Spin-Start.Spin);
            if (Moved) Point=Moved->Raw.Pos;
            else Point.reset();
        }
        if (!Point)
        {
            DropTrial(Host);
            Aimed=false;
            Trial.State=Model::Reject(Model::Reason::BadGeometry,"Face the jig");
            return Trial.State;
        }
        // Intersecting an oblique ray can leave a few ulps of axial drift.
        // Keep the player's actual depth, including the two fixed planes.
        Point->X=Draft.Raw.Pos.X;
        if (BearingGuide && Draft.Magnet && !Bypass && !Draft.Grid &&
            (*Point-*BearingGuide).Norm()<=6.)
        {
            Point->Y=BearingGuide->Y;
            Point->Z=BearingGuide->Z;
        }
        if (Aimed && Free==Bypass && (*Point-Draft.Raw.Pos).Norm()<1.e-6) return Trial.State;
        Free=Bypass;
        Draft.Raw.Pos=*Point;
        if (!Chosen) Draft.Candidate=0;
        Aimed=true;
        return Fit(S,Host);
    }
    template<class Station>
    Model::Reply Adjust(const Model::Snapshot& S,Station& Host,Adjustment What,int Step,bool Fine=false)
    {
        if (!AccessNow(S,Host) || !Aimed || (Step!=-1 && Step!=1))
            return Model::Reject(Model::Reason::NoDraft,"Aim at the jig first");
        auto& P=Draft.Raw;
        const double Cm=Step*(Fine ? .1 : 1.);
        const double Angle=Step*Tau/(Fine ? 360. : 24.);
        if ((P.Type==Kind::Load || P.Type==Kind::Limit) &&
            (What==Adjustment::Depth || What==Adjustment::Tilt || What==Adjustment::Spin ||
             What==Adjustment::Yaw || What==Adjustment::Surface))
            return Model::Reject(Model::Reason::WrongKind,"Fixed guide plane. Aim to change height");
        switch (What)
        {
        case Adjustment::Depth:
            // Start from the visible seat, including a refused one. A
            // 5 cm grid, plate or gear-face snap must not swallow a nudge.
            if (!ManualDepth && Trial.Ghost && !Free)
            {
                P.Pos.X=Trial.Ghost->Pos.X;
                P.Spin=Trial.Ghost->Spin;
            }
            Draft.Grid=Draft.Surface=false;
            Draft.PreserveDepth=true;
            Chosen=0;
            ManualDepth=true;
            P.Pos.X+=Cm;
            break;
        case Adjustment::Yaw: P.Yaw=std::remainder(P.Yaw+Angle,Tau); break;
        case Adjustment::Tilt: P.Tilt=std::remainder(P.Tilt+Angle,Tau); break;
        case Adjustment::Spin: P.Spin=std::remainder(P.Spin+Angle,Tau); break;
        case Adjustment::Size:
            if (P.Type==Kind::Shaft) P.Length=std::clamp(P.Length+Cm,4.,80.);
            else if (P.Type==Kind::Drum) P.BarrelCm=Step>0 ? 8. : 5.;
            else if (P.Type==Kind::Load) P.PayloadKg=std::clamp(P.PayloadKg*(Step>0 ? 2. : .5),2.,8.);
            else if (P.Type==Kind::Gear || P.Wheel()) P.Teeth.Count=std::clamp(P.Teeth.Count+Step,20,48);
            else return Model::Reject(Model::Reason::WrongKind,"Fixed size");
            P.Size();
            break;
        case Adjustment::Module:
            if (P.Type!=Kind::Gear) return Model::Reject(Model::Reason::WrongKind,"Choose a spur gear");
            P.Teeth.Module=P.Teeth.Module==2. ? 1.5 : 2.;
            P.Size();
            break;
        case Adjustment::Grid: Draft.Grid=!Draft.Grid; break;
        case Adjustment::Angles: Draft.Angular=!Draft.Angular; break;
        case Adjustment::Surface: Draft.Surface=!Draft.Surface; break;
        case Adjustment::Magnet:
            Draft.Magnet=!Draft.Magnet;
            Draft.PreserveDepth=ManualDepth=false;
            Chosen=0;
            break;
        case Adjustment::Target:
            if (!Trial.SnapCount) return Model::Reject(Model::Reason::NoDraft,"No snap target");
            Draft.Candidate=Trial.Ghost ? (Draft.Candidate+Step+Trial.SnapCount)%Trial.SnapCount : 0;
            Chosen=Trial.SnapIds[Draft.Candidate];
            break;
        }
        if (!Chosen) Draft.Candidate=0;
        return Fit(S,Host);
    }
    template<class Station>
    const Model::Proposal* Show(const Model::Snapshot& S,Station& Host)
    {
        return AccessNow(S,Host) ? &Trial : nullptr;
    }
    Model::Placement Settings() const
    {
        auto Effective=Draft;
        if (Free)
        {
            Effective.Magnet=Effective.Grid=Effective.Angular=Effective.Surface=false;
            Effective.Candidate=0;
        }
        return Effective;
    }
    template<class Station>
    Model::Reply Confirm(const Model::Snapshot& S,Station& Host,Model::Token Displayed)
    {
        if (!AccessNow(S,Host) || !Aimed || !Displayed.Sequence || Trial.Key!=Displayed ||
            Trial.State.Status!=Model::Result::Preview || !Trial.Ghost)
            return Model::Reject(Model::Reason::Stale,"Check the part preview");
        const auto Key=Trial.Key;
        Trial={};
        Cancel(Host);
        return Host.Submit(Key);
    }
};
}
