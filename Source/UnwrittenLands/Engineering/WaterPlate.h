#pragma once
#include "Penstock.h"

// The jig owns exactly two mobile vessels. Removing one stores the sealed
// vessel on the floor. It never creates a replacement water inventory.
namespace Ingenuity::Fittings
{
inline const char* Label(Kind K)
{
    constexpr const char* Names[]={"Tank A","Tank B","Pipe","Elbow","Gate valve","Check valve"};
    return K<=Kind::Check ? Names[int(K)] : "Unknown";
}

class WaterPlate
{
    using Store=Confluence::PortV1::FStore;
    struct Vessels { Store A,B; };
    static constexpr double Weight=9806.65;
    static constexpr double Dt=1./30.;
    static FGuid Fixture() {return FGuid{0x49474503,0x50495045,1,1};}
    static FGuid Serial(unsigned N) {return FGuid{0x49474503,0x54414e4b,1,N};}
    Vessels Water{{Fixture(),Serial(1),0,216000000,240000000,0.,.30},
                  {Fixture(),Serial(2),0, 24000000,240000000,0.,.30}};
    static double Energy(const Store& S)
    {
        const double V=double(S.VolumeUL)*1.e-9;
        return Weight*V*(S.FloorM+.5*V/S.AreaM2);
    }
    static double Energy(const Vessels& W) {return Energy(W.A)+Energy(W.B);}
    const double InitialJ=Energy(Water);
    static bool Same(const Store& S,unsigned Id)
    {
        return Confluence::PortV1::Valid(S) && S.World==Fixture() && S.Id==Serial(Id) &&
            S.CapacityUL==240000000 && S.AreaM2==.30;
    }
    static bool Bound(const Vessels& W)
    {
        return Same(W.A,1) && Same(W.B,2) && W.A.VolumeUL+W.B.VolumeUL==240000000;
    }
    static bool Move(Store& S,double Z)
    {
        if (S.FloorM==Z) return true;
        if (S.Revision>=MAX_uint64-1) return false;
        S.FloorM=Z;
        ++S.Revision;
        return true;
    }
    double Debt=0.;
    PenstockDetail::Gates Drives{};
    std::uint32_t Proposal=0;
    bool Sleeping=true;
    bool Stop()
    {
        Sleeping=true; Debt=0.; Last={}; Last.Why=Note="Transfer refused   Check fittings";
        return false;
    }
    bool Settle(Vessels& W,PenstockDetail::Gates& Next,double Time,Meter& Result,bool& Moving) const
    {
        if (Built.Count<0 || Built.Count>int(Next.size())) return false;
        for (int I=0;I<Built.Count;++I)
        {
            const auto& P=Built.Parts[I];
            if (P.Type!=Kind::Valve) continue;
            auto& Gate=Next[I];
            if (!Gate.Matches(P)) return false;
            Gate.Stem.Advance(Time,P.Opening);
            Moving|=Gate.Stem.Moving(P.Opening);
        }
        // Dry or disconnected valves still turn. Publish the new spindle
        // positions together with the stores only after all checks pass.
        if (!Path.Valid) return true;
        Result=PenstockDetail::TransferAt(W.A,W.B,Built,Path,Time,&Drives);
        return Result.Valid && Bound(W) && W.A.VolumeUL-Water.A.VolumeUL==-Result.SignedUL &&
            W.B.VolumeUL-Water.B.VolumeUL==Result.SignedUL && Result.HeatJ>=0. &&
            std::abs(Energy(Water)-Energy(W)-Result.HeatJ)<1.e-7;
    }
    bool SameBore(const Route& Next) const
    {
        if (!Path.Valid || !Next.Valid || Path.Count!=Next.Count || Path.Entry!=Next.Entry) return false;
        for (int I=0;I<Next.Count;++I)
        {
            Piece Prior=Path.Snapshot[I];
            if (Prior.Type==Kind::Valve) Prior.Opening=Next.Snapshot[I].Opening;
            if (Prior!=Next.Snapshot[I]) return false;
        }
        return true;
    }
    bool Publish(const Bed& Next,int Selection)
    {
        if (Revision>=0xfffffffeu || Debt>=Dt || !Bound(Water)) return false;
        Vessels W=Water;
        const auto RouteAfter=Trace(Next);
        const bool Continuous=SameBore(RouteAfter);
        const bool SameLine=Continuous && Path.Snapshot==RouteAfter.Snapshot;
        // Unrelated edits retain the fractional step and live meter. Pay
        // any remaining time on the old line before moving either tank.
        Meter Remainder{};
        auto Current=Drives;
        bool Moving=false;
        if (!SameLine && !Sleeping && Debt>0. && !Settle(W,Current,Debt,Remainder,Moving)) return Stop();
        const double Prior=Energy(W);
        double ZA=0.,ZB=0.;
        PenstockDetail::Gates Installed{};
        Moving=false;
        for (int I=0;I<Next.Count;++I)
        {
            const auto& P=Next.Parts[I];
            if (P.Type==Kind::TankA) ZA=P.Pos.Z*.01;
            if (P.Type==Kind::TankB) ZB=P.Pos.Z*.01;
            if (P.Type==Kind::Valve)
            {
                // New stock is clamped at the preview setting. A re-seated
                // valve keeps its travel and velocity, even after compaction.
                auto& Gate=Installed[I];
                const int Old=Built.Index(P.Id);
                Gate.Id=P.Id;
                Gate.Target=P.Opening;
                Gate.Stem=Old>=0 && Current[Old].Id==P.Id ? Current[Old].Stem :
                    GateMotion{double(P.Opening),0.};
                Moving|=Gate.Stem.Moving(P.Opening);
            }
        }
        if (!Move(W.A,ZA) || !Move(W.B,ZB) || !Bound(W)) return false;
        // External work to raise the liquid is charged on every edit.
        // A downward move dissipates the drop without recovering work.
        const double Delta=Energy(W)-Prior;
        HeatJ+=Remainder.HeatJ;
        if (Delta>0.) LiftJ+=Delta; else SetDownJ-=Delta;
        Water=W;
        Drives=Installed;
        Built=Next;
        Path=RouteAfter;
        if (!SameLine)
        {
            if (!Continuous) {Last={}; Distance=0.;}
            Sleeping=!Path.Valid && !Moving;
            Debt=0.;
        }
        else if (Moving) Sleeping=false;
        ++Revision;
        Active=-1;
        Held=false;
        Choose(Selection);
        Note=Path.Valid ? "Sealed route" : Path.Why;
        return true;
    }
public:
    Bed Built{};
    Route Path{};
    Meter Last{};
    std::uint32_t Revision=1;
    double LiftJ=0.,SetDownJ=0.,HeatJ=0.,Distance=0.;
    std::array<Pair,24> Neighbours{};
    int Active=-1,Hits=0,Targets=0,Choice=0;
    bool Held=false,Snap=false,Fine=false,Allowed=false;
    Point Cursor{-130.,160.};
    Piece Raw{},Ghost{};
    const char* Note="1   Start with the fuller tank";
    const Store& Vessel(Kind K) const {return K==Kind::TankA ? Water.A : Water.B;}
    double ValveOpening(int Slot) const
    {
        if (Slot<0 || Slot>=Built.Count || Slot>=int(Drives.size()) || !Drives[Slot].Id) return 0.;
        const auto& Gate=Drives[Slot];
        // Sample the same analytic stroke at the frame's fraction of the
        // current step. This never advances stores or modifies the stem.
        return Gate.Stem.At(std::min(Dt,Debt),Gate.Target);
    }
    double Balance() const {return InitialJ+LiftJ-SetDownJ-HeatJ-Energy(Water);}
    bool Selected() const {return Active>=0 && Active<Built.Count;}
    const Piece* Focus() const {return Held ? &Ghost : Selected() ? &Built.Parts[Active] : nullptr;}
    void Inspect()
    {
        Hits=0;
        const auto* P=Focus();
        for (int I=0;I<Built.Count;++I)
        {
            auto& M=Neighbours[I];
            M=P && P->Id!=Built.Parts[I].Id ? Compare(*P,Built.Parts[I]) : Pair{};
            Hits+=int(M.Status!=Match::None);
        }
    }
    void Preview()
    {
        if (!Held) return;
        Ghost=Raw;
        Targets=0;
        // Try all opposing contact faces within a single coarse step.
        // A snap only changes pose. Put still checks every body and port.
        if (Snap)
        {
            std::array<Point,96> Offsets{};
            for (int I=0;I<Built.Count;++I)
            {
                const auto& B=Built.Parts[I];
                if (B.Id==Raw.Id) continue;
                for (int J=0;J<Raw.Exits();++J) for(int K=0;K<B.Exits();++K)
                {
                    const auto A0=Raw.Normal(J),B0=B.Normal(K);
                    const auto U=Raw.Port(J),V=B.Port(K);
                    const Point D{V.Y-U.Y,V.Z-U.Z};
                    if (A0.Y*B0.Y+A0.Z*B0.Z<-.9999 && std::hypot(D.Y,D.Z)<=10.0001)
                        Offsets[Targets++]=D;
                }
            }
            if (Targets)
            {
                const auto& D=Offsets[Choice%Targets];
                Ghost.Pos.Y+=D.Y; Ghost.Pos.Z+=D.Z;
            }
        }
        const char* Why="Enter   Clamp and seal";
        auto Trial=Built;
        Allowed=Trial.Put(Ghost,Why);
        Note=Allowed ? "Enter   Clamp and seal" : Why;
        Inspect();
    }
    void Pick(Kind K)
    {
        Raw={}; Raw.Type=K; Raw.Pos=Cursor;
        if (K==Kind::TankB) Raw.Turn=2;
        Held=true; Choice=0; Proposal=Revision; Preview();
    }
    void Choose(int Index)
    {
        if (Index<0 || Index>=Built.Count || Held) {Inspect();return;}
        Active=Index;
        Cursor=Built.Parts[Index].Pos;
        Note=Label(Built.Parts[Index].Type);
        Inspect();
    }
    void Cycle()
    {
        if (Held) {Choice=(Choice+1)%std::max(1,Targets); Preview();}
        else if (Built.Count) Choose((Active+1)%Built.Count);
    }
    void Edit()
    {
        if (!Selected() || Held) return;
        Raw=Built.Parts[Active]; Held=true; Choice=0; Proposal=Revision; Preview();
    }
    void Shift(double Y,double Z)
    {
        if (!Held) Edit();
        if (!Held) return;
        Raw.Pos.Y+=Y; Raw.Pos.Z+=Z;
        Preview();
    }
    void Rotate()
    {
        if (!Held) Edit();
        if (!Held) return;
        Raw.Turn=(Raw.Turn+(Raw.Type==Kind::TankA || Raw.Type==Kind::TankB ? 2 : 1))%4;
        Preview();
    }
    void Cancel()
    {
        Held=false; Targets=0; Inspect(); Note="Preview cancelled";
    }
    bool Commit()
    {
        if (!Held) {Edit();return false;}
        if (Proposal!=Revision) {Note="Fitting changed   Cancel and retry";return false;}
        auto Next=Built;
        const char* Why="Invalid fitting";
        if (!Next.Put(Ghost,Why)) { Note=Why;return false; }
        const int I=Ghost.Id ? Next.Index(Ghost.Id) : Next.Count-1;
        return Publish(Next,I);
    }
    bool Remove()
    {
        if (Held) {Cancel();return false;}
        if (!Selected()) return false;
        auto Next=Built;
        return Next.Remove(Built.Parts[Active].Id) && Publish(Next,std::min(Active,Next.Count-1));
    }
    void Adjust(int Direction)
    {
        if (!Held && Selected() && Built.Parts[Active].Type==Kind::Valve)
        {
            auto Next=Built;
            auto& V=Next.Parts[Active];
            const int Opening=std::clamp(V.Opening+Direction,0,4);
            if (Opening!=V.Opening) { V.Opening=Opening; Publish(Next,Active); }
            return;
        }
        if (!Held) Edit();
        if (!Held) return;
        if (Raw.Type==Kind::Pipe) Raw.Length=std::clamp(Raw.Length+10.*Direction,20.,140.);
        if (Raw.Type==Kind::Valve) Raw.Opening=std::clamp(Raw.Opening+Direction,0,4);
        Preview();
    }
    bool Advance(double Seconds)
    {
        if (!(Seconds>=0. && Seconds<=3600.-Debt)) return Stop();
        if (Sleeping) return true;
        Debt+=Seconds;
        for(int I=0;I<16 && Debt>=Dt-1.e-12;++I)
        {
            if (!Bound(Water)) return Stop();
            auto W=Water;
            auto Next=Drives;
            Meter Result;
            bool Moving=false;
            if (!Settle(W,Next,Dt,Result,Moving)) return Stop();
            Water=W;
            Drives=Next;
            Last=Result;
            HeatJ+=Result.HeatJ;
            Distance=std::fmod(Distance+Result.SpeedMs*Dt*100.,100000.);
            Debt=std::max(0.,Debt-Dt);
            if (!Result.SignedUL && !Moving) {Sleeping=true;Debt=0.;break;}
        }
        return true;
    }
};
}
