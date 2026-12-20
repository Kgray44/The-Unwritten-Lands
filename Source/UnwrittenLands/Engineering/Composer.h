#pragma once
#include "ForgeDrive.h"
namespace Ingenuity::Forge
{
// One catalogue with separate editable instances. Driver changes and
// construction both release the hand and arrest inertia before remeshing.
struct Composer
{
    Layout Built;
    // Transient ground installation only. The registered workshop has
    // no external leads and its wire history and save format stay intact.
    std::array<Wire,Train::MaxCores> Routed{};
    int RoutedCount=0;
    std::span<const Wire> Cores() const
    {
        return {Routed.data(),static_cast<std::size_t>(RoutedCount)};
    }
    Train Network;
    Motion Power;
    // Set only by the host while a finite inlet owns the machine clock.
    bool WaterClock=false;
    std::array<Layout,16> Undo{},Redo{};
    int Past=0,Future=0,Active=-1,Target=0;
    Part Raw{},Ghost{};
    Loop Draft{};
    Wire Lead{};
    int Pin=0;
    bool CanLand=false;
    std::array<std::array<bool,2>,MaxParts> WireChoices{};
    std::uint32_t WireRevision=0;
    Track Preview{};
    Vec Cursor{0.,-60.,140.};
    bool Holding=false,Detail=false,Magnet=false,Grid=false,Angular=false,Fine=false,Local=false,Surface=false;
    int Candidates=0;
    std::array<std::uint32_t,MaxParts> CandidateIds{};
    const char* Note="1 to 9   Pick a component";
    std::uint32_t Revision=1;
    std::uint32_t GeometryRevision=1;
    std::array<Relation,MaxParts> Contacts{};
    int Hits=0;
    bool Blocked=false;
    State Signal=State::None;
    std::uint32_t Focus() const {return Active>=0 && Active<Built.Count ? Built.Parts[Active].Id : 0;}
    void Inspect()
    {
        Hits=0;
        Signal=State::None;
        Blocked=false;
        if (!Holding && !Focus()) return;
        const auto& P=Holding ? Ghost : Built.Parts[Active];
        for (int I=0;I<Built.Count;++I)
        {
            auto& R=Contacts[I];
            R=Built.Parts[I].Id==P.Id ? Relation{} : Compare(P,Built.Parts[I]);
            if (R.Status==State::None) continue;
            Signal=std::max(Signal,R.Status);
            ++Hits;
        }
        auto Probe=P;
        if (!Probe.Id) Probe.Id=Built.Next;
        if (!Probe.Fits()) { Signal=State::Block; Note="Outside the jig"; }
        else if (Holding && !Built.RoutesClear(P)) { Signal=State::Block; Note="Check wire, belt or chain clearance"; }
        Blocked=Signal==State::Block;
    }
    void PlacePreview(bool PreserveDepth=false)
    {
        if (!Holding) { Inspect(); return; }
        Ghost=Raw;
        if (Grid)
        {
            auto Round=[](double A){return 5.*std::round(A/5.);};
            Ghost.Pos={Round(Raw.Pos.X),Round(Raw.Pos.Y),Round(Raw.Pos.Z)};
        }
        if (Angular)
        {
            auto Round=[](double A){return Tau*std::round(24.*A/Tau)/24.;};
            Ghost.Yaw=Round(Raw.Yaw); Ghost.Tilt=Round(Raw.Tilt); Ghost.Spin=Round(Raw.Spin);
        }
        if (Surface && Ghost.Type!=Kind::Load)
        {
            Ghost.Yaw=Ghost.Tilt=0.;
            Ghost.Pos.X=40.-Ghost.Length*.5;
        }
        if (Ghost.Type==Kind::Limit)
        {
            Ghost.Spin=0.;
            for (int I=0;I<Built.Count;++I)
                if (BedSeat(Built.Parts[I],Ghost)) Ghost.Spin=Tau*.5;
        }
        Candidates=0;
        std::array<Part,MaxParts> Possible{};
        if (Magnet)
        {
            for (int I=0;I<Built.Count;++I)
            {
                const auto& Other=Built.Parts[I];
                if (Other.Id==Ghost.Id) continue;
                auto P=Ghost;
                const auto Axis=Other.Axis(),D=P.Pos-Other.Pos;
                const double Offset=Axis.Dot(D);
                const auto Planar=D-Axis*Offset;
                const double Distance=Planar.Norm();
                if (P.Type==Kind::Load && Other.Type==Kind::Drum && std::abs(P.Pos.Y-Other.Pos.Y)<=16.)
                {
                    P.Pos.Y=Other.Pos.Y+(P.Pos.Y>=Other.Pos.Y ? Other.BarrelCm : -Other.BarrelCm);
                    if (!RopeSeat(Other,P)) continue;
                }
                else if (P.Type==Kind::Limit && Other.Type==Kind::Load &&
                    std::abs(P.Pos.Y-Other.Pos.Y-22.)<=8. && std::abs(P.Pos.Z-Other.Pos.Z)<=8.)
                {
                    P.Pos={33.,Other.Pos.Y+22.,Other.Pos.Z};
                    P.Spin=Tau*.5;
                }
                else if (P.Type==Kind::Limit && Other.Type==Kind::Load && std::abs(P.Pos.Y-Other.Pos.Y)<=12.)
                {
                    P.Pos.Y=Other.Pos.Y;
                    if (!LimitSeat(Other,P)) continue;
                }
                else if (!PreserveDepth && P.Type==Kind::Gear && Other.Type==Kind::Gear && Distance>0. &&
                    P.Teeth.Module==Other.Teeth.Module && std::abs(Distance-P.Radius-Other.Radius)<=15. &&
                    std::abs(Offset)<=12.)
                {
                    P.Pos=Other.Pos+Planar*((P.Radius+Other.Radius)/Distance);
                    P.Yaw=Other.Yaw; P.Tilt=Other.Tilt;
                    P.Spin=std::remainder(P.Spin+Phase(P,Other)*Tau/P.Teeth.Count,Tau);
                }
                else if ((Other.Type==Kind::Shaft)!=(P.Type==Kind::Shaft) && Distance<=12.)
                {
                    P.Pos=Other.Pos+Axis*Offset;
                    P.Tilt=Other.Tilt; P.Yaw=Other.Yaw;
                    // A shaft can come first in the snap list. Phase the teeth
                    // against an actual mating gear without moving the axle.
                    if (P.Type==Kind::Gear && !PreserveDepth)
                    {
                        for (int J=0;J<Built.Count;++J)
                        {
                            const auto& Mate=Built.Parts[J];
                            if (Mate.Id==P.Id || Mate.Type!=Kind::Gear || Mate.Teeth.Module!=P.Teeth.Module) continue;
                            auto Timed=P;
                            Timed.Spin=std::remainder(P.Spin+Phase(P,Mate)*Tau/P.Teeth.Count,Tau);
                            if (Compare(Timed,Mate).Connected()) {P=Timed;break;}
                        }
                    }
                }
                else continue;
                if (Compare(P,Other).Connected() || RopeSeat(Other,P) || LimitSeat(Other,P) || BedSeat(Other,P))
                {
                    CandidateIds[Candidates]=Other.Id;
                    Possible[Candidates++]=P;
                }
            }
            if (Candidates) Ghost=Possible[Target%Candidates];
        }
        Note="Enter   Fit     Backspace   Cancel";
        Inspect();
    }
    void Halt()
    {
        Power.Stop(Network);
        Power.Trip=false;
    }
    void Pick(Kind K)
    {
        Halt();
        Draft={}; Preview={}; Lead={}; Pin=0;
        Holding=true; Target=0;
        Raw=Make(K);
        Raw.Pos.Y=Cursor.Y; Raw.Pos.Z=Cursor.Z;
        PlacePreview();
    }
    void Contact(int Terminal)
    {
        if (Holding || !Focus()) return;
        Pin=Terminal==1 ? 1 : 0;
        const auto& P=Built.Parts[Active];
        CanLand=false;
        if (!P.Terminal()) {Note="Choose a binding post"; return;}
        if (!Lead.A) {Note="B   Start lead from selected post";return;}
        Lead.B=P.Id; Lead.To=Pin;
        if (WireRevision!=Revision) {Note="Layout changed   Cancel and retry";return;}
        if (!WireDetail::Accessible(P)) {Note="Seat device against the plate";return;}
        if (Lead.A==Lead.B && Lead.From==Lead.To) {Note="Pick a different post";return;}
        for (int I=0;I<Built.Wires;++I)
        {
            const auto& W=Built.Cables[I];
            const bool A=W.Uses(Lead.A,Lead.From), B=W.Uses(Lead.B,Lead.To);
            if (A && B) {Note="Posts already joined";return;}
        }
        if (Built.Wires>=MaxWires) {Note="Lead limit reached";return;}
        CanLand=WireChoices[Active][Pin];
        Note=CanLand ? "Enter   Attach insulated lead" : "Route obstructed   Move a part";
    }
    void Select(int I)
    {
        if (I>=0 && I<Built.Count)
        {
            if (Lead.A && !Built.Parts[I].Terminal()) {Note="Choose a generator, switch or lamp";return;}
            Active=I; Cursor=Built.Parts[I].Pos;
            Note=Name(Built.Parts[I].Type);
            Inspect();
            if (Lead.A) Contact(Pin);
        }
    }
    void Cycle(int D=1)
    {
        if (Holding) { ++Target; PlacePreview(); }
        else if (Lead.A)
        {
            for (int J=1;J<=Built.Count;++J)
            {
                const int I=(Active+D*J+Built.Count)%Built.Count;
                if (Built.Parts[I].Terminal()) { Select(I); break; }
            }
        }
        else if (Built.Count) Select((Active+D+Built.Count)%Built.Count);
    }
    void Edit(bool Copy=false)
    {
        if (Holding || Lead.A || !Focus()) return;
        Halt();
        Draft={}; Preview={};
        Raw=Built.Parts[Active];
        if (Copy) Raw.Id=0;
        Holding=true;
        Target=0;
        PlacePreview();
    }
    void Translate(Vec Delta)
    {
        if (!Holding) Edit();
        if (!Holding) return;
        Raw.Pos=Raw.Pos+(Local ? Raw.Axis()*Delta.X+Raw.Side()*Delta.Y+Raw.Up()*Delta.Z : Delta);
        PlacePreview();
    }
    void Variant(int Direction)
    {
        if (!Holding) Edit();
        if (!Holding) return;
        if (Raw.Type==Kind::Shaft) Raw.Length=std::clamp(Raw.Length+Direction*5.,15.,80.);
        else Raw.Teeth.Count=std::clamp(Raw.Teeth.Count+Direction*(Fine ? 1 : 10),20,48);
        Raw.Size();
        PlacePreview();
    }
    void Cancel()
    {
        Holding=false; Target=0; Draft={}; Preview={}; Lead={}; CanLand=false;
        Note="Draft cleared"; Inspect();
    }
    static void Remember(std::array<Layout,16>& History,int& N,const Layout& L)
    {
        if (N==16)
        {
            for (int I=1;I<16;++I) History[I-1]=History[I];
            --N;
        }
        History[N++]=L;
    }
    void Change(Layout Next,int I,bool Record=true)
    {
        if (!Power.Keeps(Next)) { Note="Discharge the battery before removal"; return; }
        // The manual contacts live in history. Roller compression is
        // measured again, never restored from an old wiring snapshot.
        if (!Power.HeightM) GuidedWinch::AtRest(Next);
        Halt();
        if (Record) { Remember(Undo,Past,Built); Future=0; }
        Next.Next=std::max(Next.Next,Built.Next);
        Built=Next;
        Holding=false; Draft={}; Preview={}; Lead={}; CanLand=false;
        Network.Build(Built,-1,-1,Cores());
        Power.Connect(Built,Network);
        Active=-1;
        Select(std::min(I,Built.Count-1));
        ++Revision;
        ++GeometryRevision;
        Inspect();
    }
    void History(bool Forward)
    {
        if (Power.HeightM>0.) {Note="Lower the load before restoring a layout";return;}
        auto& N=Forward ? Future : Past;
        if (N==0 || Holding || Lead.A || Draft.Count) { Note="Finish edits or check history"; return; }
        if (!Power.Keeps((Forward ? Redo : Undo)[N-1])) { Note="Discharge the battery before removal"; return; }
        Remember(Forward ? Undo : Redo,Forward ? Past : Future,Built);
        const auto Previous=(Forward ? Redo : Undo)[--N];
        Change(Previous,Previous.Count-1,false);
        Note=Forward ? "Redone" : "Undone";
    }
    bool Commit()
    {
        auto Copy=Built;
        if (Lead.A)
        {
            Contact(Pin);
            if (!CanLand || WireRevision!=Revision || !Copy.Connect(Lead)) return false;
            Change(Copy,Active); Note="Lead attached"; return true;
        }
        if (Draft.Count)
        {
            if (!Copy.Fit(Draft)) { Note="Check tension and free rims"; return false; }
            Change(Copy,Active); Note="Loop fitted"; return true;
        }
        if (!Holding) {Edit();return false;}
        if (Blocked) { Inspect(); return false; }
        if (!Copy.Put(Ghost)) { Note="Part limit or invalid size"; return false; }
        const int I=Ghost.Id ? Copy.Index(Ghost.Id) : Copy.Count-1;
        Change(Copy,I); Note="Fitted"; return true;
    }
    void Remove()
    {
        if (Holding || Lead.A || Draft.Count) {Cancel();return;}
        auto Copy=Built;
        if (Copy.Remove(Focus())) {Change(Copy,Active); Note="Removed"; }
    }
    void RouteWheel()
    {
        if (!Holding && Focus() && Built.Parts[Active].Terminal() && !Draft.Count)
        {
            if (Lead.A) {Note="Enter to attach, Backspace to cancel";return;}
            if (!WireDetail::Accessible(Built.Parts[Active])) {Note="Seat device against the plate";return;}
            Halt();
            Lead.A=Focus(); Lead.From=Pin; WireRevision=Revision;
            // Fixed posts do not follow armature spin. Candidate geometry
            // remains valid until a layout change, which ends the draft.
            for (int I=0;I<Built.Count;++I)
                for (int J=0;J<2;++J)
                    WireChoices[I][J]=Built.Parts[I].Terminal() &&
                        Built.WireClear({0,Lead.A,Built.Parts[I].Id,Lead.From,J});
            Contact(Pin);
            Note="Tab   Next device     [ or ]   Post";
            return;
        }
        if (Holding || !Focus() || !Built.Parts[Active].Wheel()) {Note="Select a pulley or sprocket"; return;}
        if (Draft.Count>=6) {Note="Loop has six wheels";return;}
        for(int I=0;I<Draft.Count;++I) if(Draft.Wheel[I]==Focus()) {Note="Already selected";return;}
        Halt();
        Draft.Wheel[Draft.Count++]=Focus();
        Preview=Built.EvaluatePath(Draft);
        Note=Draft.Count==1 ? "Choose another rim and press B" : Preview.Valid ? Preview.Why : "Route needs compatible rims";
    }
    void Tension(int Direction)
    {
        if (Lead.A || Holding) {Note="Finish the preview first"; return;}
        if (!Draft.Count && Focus() && Built.Parts[Active].Terminal())
        {
            for (int I=Built.Wires-1;I>=0;--I)
                if (Built.Cables[I].Uses(Focus(),Pin))
                {
                    auto Copy=Built;
                    Copy.Unplug(I); Change(Copy,Active);
                    Note="Last lead removed from post"; return;
                }
            Note="No lead on this post";
            return;
        }
        if (!Draft.Count && Focus())
        {
            for(int R=0;R<Built.Routes;++R)
                for(int K=0;K<Built.Paths[R].Count;++K)
                    if (Built.Paths[R].Wheel[K]==Focus())
                    {
                        auto Copy=Built;
                        Copy.Unroute(R);
                        Change(Copy,Active);
                        Note="Loop removed";
                        return;
                    }
        }
        if (!Preview.Valid) return;
        Draft.Rest=Preview.Rest+Direction*(Preview.Links ? Preview.PitchCm : .2);
        Preview=Built.EvaluatePath(Draft);
        Note=Preview.Why;
    }
    // Switching changes reflected load, never shaft position or stored
    // kinetic energy. Retain the same speed up to the next solver step.
    // A closed NC contact can be wired into any branch. Only a physical
    // edge changes the graph. No synthetic stop, current or motor command.
    void SenseLimit()
    {
        const auto& H=Network.Lift;
        if (!Network.Valid || H.MaxM<=0. || (H.Limit<0 && H.Bed<0)) return;
        Part* Upper=H.Limit>=0 ? &Built.Parts[H.Limit] : nullptr;
        Part* Lower=H.Bed>=0 ? &Built.Parts[H.Bed] : nullptr;
        const bool OldTop=Upper && Upper->Pressed,OldBed=Lower && Lower->Pressed;
        const bool Top=H.Touches(Power.HeightM,OldTop),Bed=H.OnBed(Power.HeightM,OldBed);
        if (Top==OldTop && Bed==OldBed) return;
        Train Graph;
        if (Upper) Upper->Pressed=Top;
        if (Lower) Lower->Pressed=Bed;
        if (Revision==0xffffffffu || !Graph.Build(Built,-1,-1,Cores()) || Graph.OutputJ!=Network.OutputJ || Graph.J!=Network.J)
        {
            Power.Stop(Network); Power.Trip=true;
            if (Upper) Upper->Pressed=OldTop;
            if (Lower) Lower->Pressed=OldBed;
            Note="Check limit wiring";
            return;
        }
        Network=Graph;
        Power.Connect(Built,Network);
        ++Revision;
        Note=Bed!=OldBed ? (Bed ? "Bed limit open" : "Bed limit released") :
            (Top ? "Upper limit open" : "Upper limit released");
    }
    void ThrowSwitch()
    {
        if (Holding || Lead.A || Draft.Count || !Focus() || Built.Parts[Active].Type!=Kind::Switch)
        {Note="Select a fitted switch";return;}
        auto Next=Built;
        auto& S=Next.Parts[Active];
        if (!WireDetail::Accessible(S)) {Note="Seat switch against the plate";return;}
        S.Closed=!S.Closed;
        Train Graph;
        Graph.Build(Next,-1,-1,Cores());
        if ((Power.Turning || Power.Electric) && (!Graph.Valid || Graph.J!=Network.J || Graph.OutputJ!=Network.OutputJ))
        {Note=Graph.Why;return;}
        Remember(Undo,Past,Built); Future=0;
        Built=Next; Network=Graph;
        // A new switch topology can clear an electrical fault. A
        // mechanical trip must leave the load asleep and the blade free.
        if (Power.CellId && Power.Overcurrent) Power.Trip=false;
        Power.Connect(Built,Network);
        Power.OutputW=0.;
        Power.LampPower={};
        Power.Overcurrent=false;
        ++Revision;
        Note=Graph.Tripped ? Graph.CircuitStatus : S.Closed ? "Switch closed" : "Switch open";
        Inspect();
    }
    void Turn()
    {
        if (Holding || Draft.Count || Lead.A) { Note="Fit or cancel first"; return; }
        if (Power.Turning) { Halt(); Note="Braked"; return; }
        if (Network.Build(Built,-1,-1,Cores()) && Network.Root>=0)
        {
            Power.Trip=false;
            Power.Overcurrent=false;
            Power.Turning=true;
        }
        Note=Network.Why;
    }
};
}
