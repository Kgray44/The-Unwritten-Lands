#pragma once
#include "ForgeDrive.h"
namespace Ingenuity::Forge
{
// One catalogue with separate editable instances. Driver changes and
// construction both release the hand and arrest inertia before remeshing.
struct Composer
{
    Layout Built;
    Train Network;
    Motion Power;
    std::array<Layout,16> Undo{},Redo{};
    int Past=0,Future=0,Active=-1,Target=0;
    Part Raw{},Ghost{};
    Loop Draft{};
    Track Preview{};
    Vec Cursor{0.,-60.,140.};
    bool Holding=false,Detail=false,Magnet=false,Grid=false,Angular=false,Fine=false,Local=false,Surface=false;
    int Candidates=0;
    std::array<std::uint32_t,MaxParts> CandidateIds{};
    const char* Note="1 to 9   Pick a component";
    std::uint32_t Revision=1;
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
        else if (Holding && !Built.RoutesClear(P)) { Signal=State::Block; Note="Check belt or chain clearance"; }
        Blocked=Signal==State::Block;
    }
    void PlacePreview()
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
        if (Surface)
        {
            Ghost.Yaw=Ghost.Tilt=0.;
            Ghost.Pos.X=40.-Ghost.Length*.5;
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
                if (P.Type==Kind::Gear && Other.Type==Kind::Gear && Distance>0. &&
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
                }
                else continue;
                if (Compare(P,Other).Connected())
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
        Draft={}; Preview={};
        Holding=true; Target=0;
        Raw=Make(K);
        Raw.Pos.Y=Cursor.Y; Raw.Pos.Z=Cursor.Z;
        PlacePreview();
    }
    void Select(int I)
    {
        if (I>=0 && I<Built.Count)
        {
            Active=I; Cursor=Built.Parts[I].Pos;
            Note=Name(Built.Parts[I].Type);
            Inspect();
        }
    }
    void Cycle(int D=1)
    {
        if (Holding) { ++Target; PlacePreview(); }
        else if (Built.Count) Select((Active+D+Built.Count)%Built.Count);
    }
    void Edit(bool Copy=false)
    {
        if (Holding || !Focus()) return;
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
        Holding=false; Target=0; Draft={}; Preview={};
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
        Halt();
        if (Record) { Remember(Undo,Past,Built); Future=0; }
        Next.Next=std::max(Next.Next,Built.Next);
        Built=Next;
        Holding=false; Draft={}; Preview={};
        Network.Build(Built);
        Active=-1;
        Select(std::min(I,Built.Count-1));
        ++Revision;
        Inspect();
    }
    void History(bool Forward)
    {
        auto& N=Forward ? Future : Past;
        if (N==0 || Holding) { Note="No history available"; return; }
        Remember(Forward ? Undo : Redo,Forward ? Past : Future,Built);
        const auto Previous=(Forward ? Redo : Undo)[--N];
        Change(Previous,Previous.Count-1,false);
        Note=Forward ? "Redone" : "Undone";
    }
    bool Commit()
    {
        auto Copy=Built;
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
        if (Holding) {Cancel();return;}
        auto Copy=Built;
        if (Copy.Remove(Focus())) {Change(Copy,Active); Note="Removed"; }
    }
    void RouteWheel()
    {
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
    void Turn()
    {
        if (Holding || Draft.Count) { Note="Fit or cancel first"; return; }
        if (Power.Turning) { Halt(); Note="Braked"; return; }
        if (Network.Build(Built))
        {
            Power.Trip=false;
            Power.Turning=true;
        }
        Note=Network.Why;
    }
};
}
