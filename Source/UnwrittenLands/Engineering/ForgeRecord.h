#pragma once

#include "ForgeDrive.h"
#include <bit>
#include <cstdint>
#include <span>
#include <utility>
#include <vector>

namespace Ingenuity::Forge
{
namespace RecordDetail
{
using Byte=std::uint8_t;
using Bytes=std::span<const Byte>;
using Id=std::uint32_t;
using Wide=std::uint64_t;

// IGF3, wire version, jig definition, counts, owner, site, next ID.
// A part stores its ID, kind, tooth count, module code and seven doubles.
// Width, pressure angle, radius and other catalogue constants are rebuilt.
// A route stores its ID, wheel count, installed length and ordered IDs.
// Trailer: topology signature, flags, six motion doubles, CRC-32.
inline constexpr Id Magic=0x33464749u;
inline constexpr Byte Version=1, Definition=1;
inline constexpr std::size_t Header=20, PartSize=63, Trailer=61;
inline constexpr std::size_t MechanicalMax=Header+PartSize*MaxParts+37*MaxRoutes+Trailer;
inline constexpr std::size_t Maximum=MechanicalMax+5+14*MaxWires;
static_assert(Maximum<=65536);

inline Id Checksum(Bytes Data)
{
    Id C=~Id(0);
    for (Byte B : Data)
    {
        C^=B;
        for (int Bit=0;Bit<8;++Bit) C=(C>>1)^((C&1u) ? 0xedb88320u : 0u);
    }
    return ~C;
}

struct Writer
{
    std::vector<Byte> Data;
    void Put(Wide X,int Width)
    {
        for (int I=0;I<Width;++I) { Data.push_back(Byte(X)); X>>=8; }
    }
    void Real(double X) { Put(std::bit_cast<Wide>(X),8); }
};

struct Reader
{
    Bytes Data;
    std::size_t At=0;
    bool Good=true;
    Wide Get(int Width)
    {
        if (std::size_t(Width)>Data.size()-At) { Good=false; return 0; }
        Wide X=0;
        for (int I=0;I<Width;++I) X|=Wide(Data[At++])<<(8*I);
        return X;
    }
    double Real() { return std::bit_cast<double>(Get(8)); }
};

// Bind exact layout bytes and the rebuilt constraint graph. Quantize derived
// magnitudes to tolerate insignificant library rounding. This detects drift
// across solver changes. Neither the fingerprint nor the CRC authenticates a file.
inline Wide Signature(Bytes LayoutBytes,const Layout& L,const Train& T)
{
    Wide Hash=14695981039346656037ull;
    auto Mix=[&](Wide Word) { Hash=(Hash^Word)*1099511628211ull; };
    auto Number=[&](double X) { Mix(Wide(std::llround(X*1.e8))); };
    for (Byte B : LayoutBytes) Mix(B);
    Mix(T.Valid); Mix(T.Root+1); Mix(T.Count); Mix(T.Used);
    Number(T.J); Number(T.Drag); Number(T.Resistance); Number(T.Generator);
    for (int I=0;I<L.Count;++I)
    {
        Mix(T.Mount[I]+1); Mix(T.Supported[I]); Mix(T.Parent[I]+1);
        Number(T.Ratios[I]); Number(T.Efficiency[I]); Number(T.Rating[I]);
    }
    for (int I=0;I<T.Used;++I) Mix(T.Order[I]);
    for (int I=0;I<T.Count;++I)
    {
        const auto& E=T.Links[I];
        Mix(E.A); Mix(E.B); Mix(E.Path+1);
        Number(E.Ratio); Number(E.MaxNm); Number(E.Efficiency);
    }
    for (int I=0;I<L.Routes;++I)
    {
        const auto& P=T.Tracks[I];
        Mix(P.Valid); Mix(P.Engaged); Mix(P.Direction+1); Mix(P.Links);
        Number(P.Length); Number(P.Required); Number(P.ForceN); Number(P.Efficiency);
    }
    return Hash;
}

inline bool Geometry(const Layout& L)
{
    using FlexibleDetail::Finite;
    if (L.Count<0 || L.Count>MaxParts || L.Routes<0 || L.Routes>MaxRoutes || L.Wires<0 || L.Wires>MaxWires ||
        !L.Next || L.Next>0xfffffffeu) return false;
    for (int I=0;I<L.Count;++I)
    {
        const auto& P=L.Parts[I];
        if (!P.Id || P.Id>=L.Next || (I && L.Parts[I-1].Id>=P.Id)) return false;
        for (double V : {P.Pos.X,P.Pos.Y,P.Pos.Z,P.Tilt,P.Yaw,P.Spin,P.Radius,P.Length,
                         P.Teeth.Module,P.Teeth.Pressure,P.Teeth.Width})
            if (!Finite(V)) return false;
        if (!P.Fits() || (P.Closed && P.Type!=Kind::Switch)) return false;
        for (int J=0;J<I;++J)
            if (Compare(P,L.Parts[J]).Status==State::Block) return false;
    }
    std::array<bool,MaxParts> Occupied{};
    for (int I=0;I<L.Routes;++I)
    {
        const auto& P=L.Paths[I];
        if (!P.Id || P.Id>=L.Next || L.Index(P.Id)>=0 || (I && L.Paths[I-1].Id>=P.Id) ||
            P.Count<2 || P.Count>6 || !Finite(P.Rest) || P.Rest<=0.) return false;
        for (int J=0;J<P.Count;++J)
        {
            const int Slot=L.Index(P.Wheel[J]);
            if (Slot<0 || P.Wheel[J]>=P.Id || Occupied[Slot]) return false;
            Occupied[Slot]=true;
        }
        const auto Path=L.EvaluatePath(P);
        if (!Path.Valid || Path.Rest!=P.Rest) return false;
    }
    for (int I=0;I<L.Wires;++I)
    {
        const auto& W=L.Cables[I];
        if (!W.Id || W.Id>=L.Next || W.A>=W.Id || W.B>=W.Id || L.Index(W.Id)>=0 ||
            (I && L.Cables[I-1].Id>=W.Id) || W.From<0 || W.From>1 || W.To<0 || W.To>1 ||
            !L.WireClear(W)) return false;
        for (int J=0;J<L.Routes;++J) if (L.Paths[J].Id==W.Id) return false;
    }
    return true;
}

inline bool Behavior(const Motion& M,const Train& T)
{
    for (double V : {M.Omega,M.InputJ,M.HeatJ,M.LightJ,M.OutputW,M.Debt})
        if (!FlexibleDetail::Finite(V) || V<0. || V>1.e10) return false;
    const double Tolerance=1.e-7+M.InputJ*1.e-11;
    // The generator converts 80% at best, even while spin remains stored.
    if (M.Omega>10. || M.Debt>3600. || std::abs(M.Balance(T))>Tolerance ||
        .25*M.LightJ>M.HeatJ+Tolerance || (M.Trip && !T.Valid)) return false;
    // A stopped layout may be incomplete. All prior spin must be dissipated.
    if (M.Braking) return false; // compact file has no service-brake bit
    if (!M.Turning) return M.Omega==0. && M.Debt==0. && M.OutputW==0.;
    if (!T.Valid || M.Trip || T.Root<0 || T.J<=0.) return false;
    constexpr double Dt=1./120.;
    if (M.Omega==0.) return M.OutputW==0. && M.Debt<Dt;
    if (T.Generator==0.) return M.OutputW==0.;
    if (M.OutputW<=0. || M.OutputW*Dt>M.LightJ+Tolerance) return false;
    // A lamp reports the last midpoint work divided by Dt. Recover its prior
    // speed and require the same 120 Hz torque balance as Motion::Step.
    const double Mean=std::sqrt(M.OutputW/T.Generator);
    const double Before=2.*Mean-M.Omega;
    if (Before< -1.e-8 || Before>10.+1.e-8) return false;
    const double Torque=std::max(0.,12.-1.2*Before);
    const double Change=T.J*(M.Omega-Before);
    const double Expected=Dt*(Torque-T.Drag-T.Resistance*Mean);
    return std::abs(Change-Expected)<=1.e-8*(1.+std::abs(Change)) &&
           M.InputJ+Tolerance>=Torque*Dt*Mean;
}
}

inline bool Save(const Layout& L,const Motion& M,std::uint32_t Owner,std::uint32_t Site,
                 std::vector<std::uint8_t>& Out)
{
    using namespace RecordDetail;
    if (!Owner || !Site || !Geometry(L)) return false;
    Train T;
    T.Build(L); // only the first crank is a persistent drive source
    if (!Behavior(M,T)) return false;
    Writer W;
    W.Data.reserve(Maximum);
    bool Extended=L.Wires!=0;
    Id Closed=0;
    for (int I=0;I<L.Count;++I)
    {
        Extended|=L.Parts[I].Type>Kind::Generator;
        if (L.Parts[I].Closed) Closed|=Id(1)<<I;
    }
    W.Put(Magic,4); W.Put(Version,1); W.Put(Extended ? 2 : Definition,1);
    W.Put(L.Count,1); W.Put(L.Routes,1); W.Put(Owner,4); W.Put(Site,4); W.Put(L.Next,4);
    for (int I=0;I<L.Count;++I)
    {
        const auto& P=L.Parts[I];
        W.Put(P.Id,4); W.Put(Byte(P.Type),1); W.Put(P.Teeth.Count,1); W.Put(P.Teeth.Module==2.,1);
        for (double V : {P.Pos.X,P.Pos.Y,P.Pos.Z,P.Tilt,P.Yaw,P.Spin,P.Length}) W.Real(V);
    }
    for (int I=0;I<L.Routes;++I)
    {
        const auto& P=L.Paths[I];
        W.Put(P.Id,4); W.Put(P.Count,1); W.Real(P.Rest);
        for (int J=0;J<P.Count;++J) W.Put(P.Wheel[J],4);
    }
    if (Extended)
    {
        W.Put(Closed,4); W.Put(L.Wires,1);
        for (int I=0;I<L.Wires;++I)
        {
            const auto& F=L.Cables[I];
            W.Put(F.Id,4); W.Put(F.A,4); W.Put(F.B,4); W.Put(F.From,1); W.Put(F.To,1);
        }
    }
    W.Put(Signature(W.Data,L,T),8);
    W.Put(unsigned(M.Turning)+2u*unsigned(M.Trip),1);
    for (double V : {M.Omega,M.InputJ,M.HeatJ,M.LightJ,M.OutputW,M.Debt}) W.Real(V);
    W.Put(Checksum(W.Data),4);
    Out=std::move(W.Data);
    return true;
}

inline bool Load(std::span<const std::uint8_t> BytesIn,std::uint32_t Owner,std::uint32_t Site,
                 Layout& L,Motion& M,Train& T)
{
    using namespace RecordDetail;
    if (!Owner || !Site || BytesIn.size()<Header+Trailer || BytesIn.size()>Maximum) return false;
    const auto Body=BytesIn.first(BytesIn.size()-4);
    Reader Tail{BytesIn.last(4)};
    if (Checksum(Body)!=Tail.Get(4)) return false;
    Reader R{Body};
    if (R.Get(4)!=Magic || R.Get(1)!=Version) return false;
    const auto Catalog=R.Get(1);
    if (Catalog!=Definition && Catalog!=2) return false;
    Layout Design;
    Design.Count=int(R.Get(1)); Design.Routes=int(R.Get(1));
    if (Design.Count>MaxParts || Design.Routes>MaxRoutes ||
        R.Get(4)!=Owner || R.Get(4)!=Site) return false;
    Design.Next=Id(R.Get(4));
    for (int I=0;I<Design.Count;++I)
    {
        auto& P=Design.Parts[I];
        P.Id=Id(R.Get(4)); P.Type=Kind(R.Get(1)); P.Teeth.Count=int(R.Get(1));
        const auto Module=R.Get(1);
        if (Module>1 || P.Type>(Catalog==2 ? Kind::Switch : Kind::Generator)) return false;
        P.Teeth.Module=Module ? 2. : 1.5;
        P.Pos={R.Real(),R.Real(),R.Real()};
        P.Tilt=R.Real(); P.Yaw=R.Real(); P.Spin=R.Real();
        P.Size();
        P.Length=R.Real();
    }
    for (int I=0;I<Design.Routes;++I)
    {
        auto& P=Design.Paths[I];
        P.Id=Id(R.Get(4)); P.Count=int(R.Get(1)); P.Rest=R.Real();
        if (P.Count<2 || P.Count>6) return false;
        for (int J=0;J<P.Count;++J) P.Wheel[J]=Id(R.Get(4));
    }
    if (Catalog==2)
    {
        const auto Closed=R.Get(4);
        if (Closed>>Design.Count) return false;
        Design.Wires=int(R.Get(1));
        if (Design.Wires>MaxWires) return false;
        bool Extended=Design.Wires!=0;
        for (int I=0;I<Design.Count;++I)
        {
            Design.Parts[I].Closed=((Closed>>I)&1)!=0;
            Extended|=Design.Parts[I].Type>Kind::Generator;
        }
        if (!Extended) return false;
        for (int I=0;I<Design.Wires;++I)
        {
            auto& F=Design.Cables[I];
            F.Id=Id(R.Get(4)); F.A=Id(R.Get(4)); F.B=Id(R.Get(4)); F.From=int(R.Get(1)); F.To=int(R.Get(1));
        }
    }
    if (!R.Good || Body.size()-R.At!=Trailer-4 || !Geometry(Design)) return false;
    Train Rebuilt;
    Rebuilt.Build(Design);
    const auto Expected=Signature(Body.first(R.At),Design,Rebuilt);
    if (R.Get(8)!=Expected) return false;
    const auto Flags=R.Get(1);
    if (Flags>2) return false;
    Motion Drive;
    Drive.Turning=Flags==1; Drive.Trip=Flags==2;
    Drive.Omega=R.Real(); Drive.InputJ=R.Real(); Drive.HeatJ=R.Real();
    Drive.LightJ=R.Real(); Drive.OutputW=R.Real(); Drive.Debt=R.Real();
    if (!R.Good || R.At!=Body.size() || !Behavior(Drive,Rebuilt)) return false;
    L=Design;
    M=Drive;
    T=Rebuilt;
    return true;
}
}
