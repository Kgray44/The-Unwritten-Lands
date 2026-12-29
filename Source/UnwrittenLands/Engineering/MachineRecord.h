#pragma once
#include "WorkshopDrive.h"
#include <bit>
#include <memory>
#include <type_traits>
#include <utility>

// Portable jig records. The host owns the installation, exclusive lease,
// material rights and single-use save ledger. No disk or world access here.
namespace Ingenuity::Forge::MachineRecord
{
using Spatial::Workbench;
using Spatial::Grant;
using Spatial::Serial;
using Spatial::Id;
using Bytes=std::span<const std::uint8_t>;

struct Key
{
    Serial World=0,Owner=0,Installation=0,Ticket=0;
    bool operator==(const Key&) const=default;
    bool Matches(Grant G) const { return World && Owner && Installation && Ticket && Installation==G.Installation; }
};

struct Buffer
{
    static constexpr std::size_t Capacity=6144;
    std::array<std::uint8_t,Capacity> Data{};
    std::size_t Size=0;
    Bytes View() const { return Size<=Data.size() ? Bytes{Data.data(),Size} : Bytes{}; }
};

namespace Detail
{
// V1/V2/V3 little-endian integers and IEEE binary64. No native object or padding
// bytes. Preserve only permanent state, including gaps in the ID sequence.
static_assert(sizeof(double)==8 && std::numeric_limits<double>::is_iec559);
enum class Form : std::uint8_t { Installed=1, Pattern=2 };
struct State
{
    Key Host{};
    Serial PreviousBinding=0;
    Id Revision=1,Geometry=1;
    Layout Parts{};
    Motion Ledger{};
};

inline Id Checksum(Bytes B)
{
    Id Value=0xffffffffu;
    for (auto Octet:B)
    {
        Value^=Octet;
        for (int Bit=0;Bit<8;++Bit) Value=(Value>>1)^((Value&1u) ? 0xedb88320u : 0u);
    }
    return ~Value;
}

// A single field order for both directions. Every read and write is bounded.
struct Fields
{
    Bytes Input;
    Buffer* Output;
    std::size_t At=0;
    bool Good=true;
    Serial Word(Serial Value,unsigned Width)
    {
        const auto Limit=Output ? Output->Data.size() : Input.size();
        if (!Good || At>Limit || Width>Limit-At) { Good=false; return 0; }
        Serial Result=0;
        for (unsigned I=0;I<Width;++I,++At)
        {
            if (Output) Output->Data[At]=static_cast<std::uint8_t>(Value>>(8*I));
            else Result|=Serial(Input[At])<<(8*I);
        }
        return Output ? Value : Result;
    }
    void Number(Id& V) { V=static_cast<Id>(Word(V,4)); }
    void Number(Serial& V) { V=Word(V,8); }
    void Number(double& V) { V=std::bit_cast<double>(Word(std::bit_cast<Serial>(V),8)); }
    template<typename T> void Small(T& V,unsigned Limit)
    {
        const auto Value=Word(static_cast<Serial>(V),1);
        if (Value>Limit) { Good=false; return; }
        if constexpr (std::is_same_v<T,bool>) V=Value!=0;
        else V=static_cast<T>(Value);
    }
    bool Transfer(State& S,Form Type)
    {
        constexpr Id Magic=0x31474952u; // RIG1
        if (Word(Magic,4)!=Magic) return false;
        // Keep a V1 reader and byte-identical writer for the original tray.
        bool Lift=false;
        if (Output)
        {
            if (S.Parts.Count<0 || S.Parts.Count>MaxParts) return false;
            for (int I=0;I<S.Parts.Count;++I) Lift|=S.Parts.Parts[I].Type>=Kind::Drum;
        }
        // Only installed machines with actual external work need V3.
        const auto Version=Word(S.Ledger.ExportedJ>0. ? 3 : Lift ? 2 : 1,1);
        if ((Version!=1 && Version!=2 && Version!=3) ||
            Word(static_cast<Serial>(Type),1)!=static_cast<Serial>(Type)) return false;
        auto& K=S.Host;
        Number(K.World); Number(K.Owner); Number(K.Installation); Number(K.Ticket);
        Number(S.PreviousBinding); Number(S.Revision); Number(S.Geometry);
        auto& M=S.Ledger;
        Number(M.CellId); Number(M.StoredJ); Number(M.InputJ); Number(M.HeatJ);
        Number(M.LightJ); Number(M.WindingJ); Number(M.LoadJ);
        if (Version>=2) {Number(M.HeightM); Number(M.LiftJ);}
        if (Version==3)
        {
            Number(M.ExportedJ);
            if (Type!=Form::Installed || !(M.ExportedJ>0.)) return false;
        }
        auto& L=S.Parts;
        Number(L.Next);
        Small(L.Count,MaxParts); Small(L.Routes,MaxRoutes); Small(L.Wires,MaxWires);
        if (!Good) return false;
        for (int I=0;I<L.Count;++I)
        {
            auto& P=L.Parts[I];
            if (P.OnStand) return false;
            Number(P.Id); Small(P.Type,static_cast<unsigned>(Version>=2 ? Kind::Limit : Kind::Battery));
            Number(P.Pos.X); Number(P.Pos.Y); Number(P.Pos.Z);
            Number(P.Tilt); Number(P.Yaw); Number(P.Spin);
            Small(P.Teeth.Count,48); Number(P.Teeth.Module); Number(P.Teeth.Width); Number(P.Teeth.Pressure);
            Number(P.Radius); Number(P.Length);
            Small(P.Closed,1); Small(P.Pedestal,1);
            if (P.Type>=Kind::Drum)
            {
                Number(P.BarrelCm); Number(P.PayloadKg); Small(P.Pressed,1);
            }
        }
        for (int I=0;I<L.Routes;++I)
        {
            auto& R=L.Paths[I];
            Number(R.Id); Small(R.Count,6); Number(R.Rest);
            if (!Good || R.Count<2) return false;
            for (int J=0;J<R.Count;++J) Number(R.Wheel[J]);
        }
        for (int I=0;I<L.Wires;++I)
        {
            auto& W=L.Cables[I];
            Number(W.Id); Number(W.A); Number(W.B); Small(W.From,1); Small(W.To,1);
            Number(W.CutCm); Small(W.Stock,static_cast<unsigned>(Copper::Grade::Heavy));
        }
        if (!Good) return false;
        const auto Sum=Checksum(Output ? Bytes{Output->Data.data(),At} : Input.first(At));
        if (Word(Sum,4)!=Sum || !Good) return false;
        if (Output) Output->Size=At;
        return Output || At==Input.size();
    }
};

inline bool Idle(const Workbench& W,Grant G)
{
    const auto& C=W.C;
    const auto& M=C.Power;
    return Spatial::Detail::Check(G,C,W.Blade,true).Status==Spatial::Result::Available &&
        !W.Previewed.Key.Sequence && !W.Previewed.Ghost && !M.Trip && !M.Overcurrent &&
        !M.Released && !M.OutputW && W.View.Seen==Spatial::Detail::Mark(G,C);
}

inline bool Empty(const Workbench& W,Grant G)
{
    const auto& C=W.C;
    const auto& M=C.Power;
    return Idle(W,G) && !C.Built.Count && !C.Built.Wires && !C.Built.Routes &&
        C.Built.Next==1 && C.Revision==1 && C.GeometryRevision==1 && !C.Past && !C.Future &&
        !M.CellId && !M.StoredJ && !M.InputJ && !M.LightJ && !M.HeatJ && !M.WindingJ && !M.LoadJ &&
        !M.HeightM && !M.LiftJ && !M.ExportedJ;
}

inline bool Balanced(const Motion& M)
{
    for (const auto J:{M.StoredJ,M.InputJ,M.HeatJ,M.LightJ,M.WindingJ,M.LoadJ,M.HeightM,M.LiftJ,M.ExportedJ})
        if (!Copper::FiniteValue(J) || J<0.) return false;
    const double Epsilon=1.e-7+1.e-12*M.InputJ;
    return M.StoredJ<=Copper::PackDC::CapacityJ && M.StoredJ<=M.InputJ &&
        M.WindingJ+M.LoadJ<=M.HeatJ+Epsilon &&
        std::abs(M.InputJ-M.HeatJ-M.LightJ-M.StoredJ-M.LiftJ-M.ExportedJ)<=Epsilon;
}

// Recompute contacts, traction and circuit coefficients from real geometry.
// Do not trust a cached network or recreate an edit history containing energy.
inline bool Rebuild(const State& S,Grant G,Workbench& W)
{
    auto& C=W.C;
    C.Built=S.Parts;
    C.Revision=S.Revision;
    C.GeometryRevision=S.Geometry;
    // Validate all bounds and references before a graph can consume them.
    // Only after rebuilding can height be checked against the actual guide.
    C.Power={};
    C.Power.CellId=S.Ledger.CellId;
    C.Power.StoredJ=S.Ledger.StoredJ;
    const auto& L=C.Built;
    if (Spatial::Detail::Check(G,C,W.Blade,true).Status!=Spatial::Result::Available ||
        !L.Count || L.Next>=0xfffffffeu || C.GeometryRevision>C.Revision || !Balanced(S.Ledger)) return false;
    Id Cell=0;
    for (int I=0;I<L.Count;++I)
    {
        const auto& P=L.Parts[I];
        if (P.OnStand || P.Type>Kind::Limit || (I && P.Id<=L.Parts[I-1].Id)) return false;
        if (P.Type==Kind::Battery)
        {
            if (Cell) return false;
            Cell=P.Id;
        }
        for (int J=0;J<I;++J)
            if (Compare(P,L.Parts[J]).Status==Ingenuity::Forge::State::Block) return false;
    }
    if (Cell!=C.Power.CellId || (!Cell && C.Power.StoredJ)) return false;
    for (int I=0;I<L.Routes;++I)
    {
        const auto& R=L.Paths[I];
        if ((I && R.Id<=L.Paths[I-1].Id) || L.Index(R.Id)>=0 ||
            !(R.Rest>0. && R.Rest<=10000.) || !L.EvaluatePath(R).Valid) return false;
    }
    for (int I=0;I<L.Wires;++I)
        if ((I && L.Cables[I].Id<=L.Cables[I-1].Id) || !L.WireClear(L.Cables[I])) return false;
    if (!C.Network.Build(L) || C.Network.Tripped) return false;
    const auto& H=C.Network.Lift;
    C.Power=S.Ledger;
    if (C.Power.HeightM>H.MaxM ||
        std::abs(C.Power.LiftJ-C.Power.HeightM*H.Weight())>1.e-7) return false;
    // The drum's mechanical brake remains engaged even with the motor
    // leads unplugged. Require the actual seated drum, guide and support.
    if (C.Power.HeightM>0.)
    {
        if (H.Drum<0 || H.Load<0 || H.PitchM<=0. || H.Weight()<=0. ||
            H.Weight()>H.RatingN || H.Weight()*H.PitchM>H.BrakeNm) return false;
        const int Shaft=C.Network.Mount[H.Drum];
        if (Shaft<0 || Shaft>=L.Count || !C.Network.Supported[Shaft]) return false;
    }
    for (int I=0;I<L.Count;++I) if (L.Parts[I].Type==Kind::Limit)
    {
        const bool Press=L.Parts[I].Pressed;
        const bool Expected=L.Parts[I].BedRoller() ? H.Bed==I && H.OnBed(C.Power.HeightM,Press) :
            H.Limit==I && H.RollerM>0. && H.Touches(C.Power.HeightM,Press);
        if (Press!=Expected) return false;
    }
    C.Power.TensionN=C.Power.HeightM>0. ? H.Weight() : 0.;
    C.Power.Connect(L,C.Network);
    if (C.Power.Electric) return false;
    W.Refresh(G);
    return Idle(W,G);
}

// Editor is intentionally non-copyable. Preserve its host sequence so
// an old proposal cannot become live through a counter reset.
inline void Install(Workbench& W,Workbench& Ready) noexcept
{
    static_assert(std::is_nothrow_move_assignable_v<Composer>);
    static_assert(std::is_nothrow_move_assignable_v<Spatial::Snapshot>);
    W.C=std::move(Ready.C);
    W.View=std::move(Ready.View);
    W.Blade={};
    W.Previewed={};
    W.Dirty=true;
}

inline bool Pack(const Workbench& W,Grant G,Key K,Form Type,Buffer& Out)
{
    if (!Idle(W,G) || !W.C.Network.Valid) return false;
    State S;
    S.Parts=W.C.Built;
    S.Ledger=W.C.Power;
    S.Revision=W.C.Revision;
    S.Geometry=W.C.GeometryRevision;
    if (!Rebuild(S,G,*std::make_unique<Workbench>())) return false;
    if (Type==Form::Installed)
    {
        if (!K.Matches(G)) return false;
        S.Host=K;
        S.PreviousBinding=G.Binding;
    }
    else
    {
        S.Ledger={};
        S.Revision=S.Geometry=1;
        GuidedWinch::AtRest(S.Parts);
    }
    Buffer Result;
    if (!Fields{{},&Result}.Transfer(S,Type)) return false;
    Out=Result;
    return true;
}

// Assign one fresh range, remapping wheel and post references before changing
// any part IDs. The host reserves this range on the destination installation.
inline bool Remap(Layout& L,Id First)
{
    if (!L.Count || !L.Next || First<L.Next || First>=0xfffffffeu ||
        Id(L.Count+L.Routes+L.Wires)>=0xfffffffeu-First) return false;
    Id Next=First+Id(L.Count);
    for (int I=0;I<L.Routes;++I)
    {
        auto& R=L.Paths[I];
        R.Id=Next++;
        for (int J=0;J<R.Count;++J)
        {
            const int Slot=L.Index(R.Wheel[J]);
            if (Slot<0) return false;
            R.Wheel[J]=First+Id(Slot);
        }
    }
    for (int I=0;I<L.Wires;++I)
    {
        auto& W=L.Cables[I];
        const int A=L.Index(W.A),B=L.Index(W.B);
        if (A<0 || B<0) return false;
        W.Id=Next++; W.A=First+Id(A); W.B=First+Id(B);
    }
    for (int I=0;I<L.Count;++I) L.Parts[I].Id=First+Id(I);
    L.Next=Next;
    return true;
}
}

inline bool Capture(const Workbench& W,Grant G,Key Host,Buffer& Out)
{
    return Detail::Pack(W,G,Host,Detail::Form::Installed,Out);
}
inline bool Blueprint(const Workbench& W,Grant G,Buffer& Out)
{
    return Detail::Pack(W,G,{},Detail::Form::Pattern,Out);
}

// Restore into a newly refreshed, empty station under a rotated binding.
// The checksum only detects damage. The trusted host must atomically match
// the exact registered bytes and ticket, retire the previous live instance
// and consume the ticket once. It must hold exclusive, non-reentrant access.
template<class Admission>
bool Restore(Workbench& W,Grant G,Key Expected,Bytes Data,Admission&& Consume)
{
    if (!Expected.Matches(G) || !Detail::Empty(W,G) || Data.size()>Buffer::Capacity) return false;
    Detail::State S;
    if (!Detail::Fields{Data,nullptr}.Transfer(S,Detail::Form::Installed) ||
        S.Host!=Expected || !S.PreviousBinding || S.PreviousBinding==G.Binding) return false;
    auto Ready=std::make_unique<Workbench>();
    if (!Detail::Rebuild(S,G,*Ready)) return false;
    if (!Consume(std::as_const(Expected),Data)) return false;
    Detail::Install(W,*Ready);
    return true;
}

// Reusable geometry. The host supplies new material and an unused ID range.
// A pattern carries no installation, ticket, cell identity or paid work.
inline bool Construct(Workbench& W,Grant G,Id First,Bytes Data)
{
    if (!Detail::Empty(W,G) || Data.size()>Buffer::Capacity) return false;
    Detail::State S;
    if (!Detail::Fields{Data,nullptr}.Transfer(S,Detail::Form::Pattern) || S.Host!=Key{} ||
        S.PreviousBinding || S.Revision!=1 || S.Geometry!=1 || S.Ledger.CellId ||
        S.Ledger.StoredJ || S.Ledger.InputJ || S.Ledger.HeatJ || S.Ledger.LightJ ||
        S.Ledger.WindingJ || S.Ledger.LoadJ || S.Ledger.HeightM || S.Ledger.LiftJ || S.Ledger.ExportedJ) return false;
    auto Ready=std::make_unique<Workbench>();
    for (int I=0;I<S.Parts.Count;++I)
        if (S.Parts.Parts[I].Type==Kind::Battery) S.Ledger.CellId=S.Parts.Parts[I].Id;
    if (!Detail::Rebuild(S,G,*Ready) || !Detail::Remap(S.Parts,First)) return false;
    if (S.Ledger.CellId)
    {
        const int Slot=Ready->C.Built.Index(S.Ledger.CellId);
        if (Slot<0) return false;
        S.Ledger.CellId=S.Parts.Parts[Slot].Id;
    }
    if (!Detail::Rebuild(S,G,*Ready)) return false;
    Detail::Install(W,*Ready);
    return true;
}
}
