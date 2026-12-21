#pragma once
#include "ActiveCopper.h"
#include "CableStock.h"
#include "CablePath.h"
#include "Forge.h"
#include <limits>

namespace Ingenuity::Forge::Cable
{
struct Stamp
{
    std::uint64_t Id=0,Revision=0;
    bool operator==(const Stamp&) const=default;
};
struct Tail
{
    std::uint32_t PartId=0; // zero leaves this bank terminal open
    int Pin=0;
    double LengthCm=0.;
    Flex::Point Post{};
};
struct Wiring
{
    int Count=0,Pins=0;
    std::array<Copper::Branch,6> Edges{}; // conductor number minus one, A to B
    std::span<const Copper::Branch> Links() const {return {Edges.data(),std::size_t(Count)};}
};

// Install assigns a unique persistent cable ID and guards layout revision
// and access. Current receives the actual mount. MeasureCm receives the
// jumper origin on the jacket centreline. All queries must be read-only.
class Ends
{
    Stamp Mark{};
    Recipe Installed{};
    Path Route{};
    double JacketCm=0.;
    std::array<Support,2> Banks{};
    std::array<std::array<Tail,6>,2> Tails{};

    template<class Owner>
    static bool Present(const Path& P,int I,Owner& Host)
    {
        if (P.Pins[I].Stud)
        {
            if constexpr (requires {Host.CurrentStud(P.Pins[I]);}) return Host.CurrentStud(P.Pins[I]);
            else return false;
        }
        if (!P.Pins[I].Hanging) return Host.Current(P.Pins[I].Hit.Mount);
        if constexpr (requires {Host.FreeTip(P.Pins[I]);}) return Host.FreeTip(P.Pins[I]);
        else return false;
    }
    bool Address(int Side,int Number) const
    {
        return Mark.Id && Side>=0 && Side<2 && Number>=1 && Number<=Installed.Count;
    }
    template<class Owner>
    bool Live(Stamp Expected,const Layout& L,Owner& Host) const
    {
        if (!Mark.Id || Mark!=Expected || L.Count<0 || L.Count>MaxParts) return false;
        if (!Route.Count) return Host.Current(Banks[0]) && Host.Current(Banks[1]);
        for (int I=0;I<=Route.Count;++I)
            if (!Present(Route,I,Host)) return false;
        return true;
    }
    // Resolve by permanent ID after any compaction of the part array.
    template<class Owner>
    int Resolve(const Layout& L,int Side,int Number,Tail& T,Owner& Host) const
    {
        if (IsJoint(T.PartId))
        {
            if constexpr (requires {Host.SpliceCm(Side,Number,T.Post);})
            {
                if (T.Pin || !Route.Count || !Flex::ContactDetail::FiniteCm(T.Post)) return -1;
                T.LengthCm=Host.SpliceCm(Side,Number,T.Post);
                const double Span=(T.Post-Banks[Side].At).Size();
                if (!Copper::FiniteValue(T.LengthCm) || T.LengthCm<.1 ||
                    T.LengthCm>1000. || T.LengthCm+1.e-7<Span) return -1;
                return 2*MaxParts+int(T.PartId-JointBase);
            }
            else return -1;
        }
        const int I=L.Index(T.PartId);
        if (I<0 || T.PartId>=L.Next || T.Pin<0 || T.Pin>1) return -1;
        for (int J=I+1;J<L.Count;++J) if (L.Parts[J].Id==T.PartId) return -1;
        const auto& P=L.Parts[I];
        if (!WireDetail::Accessible(P)) return -1;
        const Vec V=P.Post(T.Pin);
        if (!P.OnStand && !P.Pedestal && V.X<WireDetail::Plane) return -1;
        const auto& S=Banks[Side];
        if constexpr (requires {Host.WorldPoint(V);}) T.Post=Host.WorldPoint(V);
        else T.Post={V.X,V.Y,V.Z};
        if (!Flex::ContactDetail::FiniteCm(T.Post)) return -1;
        const auto& Socket=Route.Pins[Side ? Route.Count : 0];
        if (Socket.Stud)
        {
            if (Socket.Stud!=T.PartId || Socket.PostPin!=T.Pin || T.Post!=Socket.Hit.Mount.At) return -1;
            T.LengthCm=0.; // the original curved boot is already in the paid span
            return 2*I+T.Pin;
        }
        T.LengthCm=Host.MeasureCm(S,Number,P,T.Pin);
        const double Span=(T.Post-S.At).Size();
        if (!Copper::FiniteValue(T.LengthCm) || !Copper::FiniteValue(Span) ||
            T.LengthCm<.1 || T.LengthCm>1000. || T.LengthCm+1.e-7<Span) return -1;
        return 2*I+T.Pin;
    }
    using Pins=std::array<std::array<int,6>,2>;
    template<class Owner>
    bool ResolveAll(Stamp Expected,const Layout& L,Owner& Host,Pins& Nodes) const
    {
        if (!Live(Expected,L,Host)) return false;
        for (int Side=0;Side<2;++Side) for (int I=0;I<Installed.Count;++I)
        {
            const auto& T=Tails[Side][I];
            if (!T.PartId) {Nodes[Side][I]=-1;continue;}
            Tail Now=T;
            Nodes[Side][I]=Resolve(L,Side,I+1,Now,Host);
            if (Nodes[Side][I]<0 || Now.Post!=T.Post || std::abs(Now.LengthCm-T.LengthCm)>1.e-7)
                return false;
        }
        return true;
    }
public:
    Stamp Seen() const {return Mark;}
    const Path* Routed() const {return Route.Count ? &Route : nullptr;}
    // A single wire uses a one-entry terminal view. Only a jacket has a
    // roll Recipe. Routed()->Stock retains the original material variant.
    const Recipe& Stock() const {return Installed;}
    int Count() const {return Mark.Id ? Installed.Count : 0;}
    Copper::Grade Gauge(int Number) const
    {
        return Address(0,Number) ? Installed.Cores[Number-1].Gauge : Copper::Grade(255);
    }
    double LengthCm() const {return JacketCm;}
    double CutCm(int Number) const
    {
        return Address(0,Number) ? JacketCm+Tails[0][Number-1].LengthCm+Tails[1][Number-1].LengthCm : 0.;
    }
    const Support* Bank(int Side) const {return Address(Side,1) ? &Banks[Side] : nullptr;}
    const Tail* Read(int Side,int Number) const
    {
        return Address(Side,Number) ? &Tails[Side][Number-1] : nullptr;
    }
    template<class Owner>
    bool Check(Stamp Expected,const Layout& L,Owner& Host) const
    {
        Pins Nodes{};
        return ResolveAll(Expected,L,Host,Nodes);
    }
    // The draft has already checked clearance and charged the measured
    // route against the roll when the owner's Install callback accepts it.
    template<class Owner>
    bool Lay(std::uint64_t Id,const Path& Receipt,Owner& Host)
    {
        if (Mark.Id || !Id || !Receipt.Valid() || Receipt.TotalCm()>2400.) return false;
        const auto& A=Receipt.Pins[0];
        const auto& B=Receipt.Pins[Receipt.Count];
        if ((A.At-B.At).Size()<=2.*Receipt.RadiusCm()) return false;
        for (int I=0;I<=Receipt.Count;++I)
            if (!Present(Receipt,I,Host)) return false;
        Route=Receipt;
        Banks={A.Hit.Mount,B.Hit.Mount};
        Banks[0].At=A.At;
        Banks[1].At=B.At;
        if (const auto* Bundle=std::get_if<Recipe>(&Route.Stock)) Installed=*Bundle;
        else
        {
            Installed.Count=1;
            Installed.Cores[0].Gauge=std::get<Copper::Grade>(Route.Stock);
        }
        if (A.Stud) Tails[0][0]={A.Stud,A.PostPin,0.,A.Hit.Mount.At};
        if (B.Stud) Tails[1][0]={B.Stud,B.PostPin,0.,B.Hit.Mount.At};
        JacketCm=Receipt.TotalCm();
        Mark={Id,1};
        return true;
    }
    template<class Owner>
    bool Lay(std::uint64_t Id,const Run& Receipt,Owner& Host)
    {
        if (Mark.Id || !Id || !Receipt.Stock.Valid() || Receipt.Stock.Count<2 ||
            Receipt.Stock.Count>6 || !Receipt.A.Id || !Receipt.B.Id || Receipt.A.Id==Receipt.B.Id ||
            !Receipt.A.Revision || !Receipt.B.Revision || !Flex::ContactDetail::FiniteCm(Receipt.A.At) ||
            !Flex::ContactDetail::FiniteCm(Receipt.B.At)) return false;
        const double Span=(Receipt.A.At-Receipt.B.At).Size();
        if (!Copper::FiniteValue(Span) || Span<=2.*Receipt.Stock.RadiusCm() ||
            !Copper::FiniteValue(Receipt.LengthCm) || Receipt.LengthCm+1.e-7<Span || Receipt.LengthCm>Roll::MaxSpanCm ||
            !Host.Current(Receipt.A) || !Host.Current(Receipt.B)) return false;
        Banks={Receipt.A,Receipt.B};
        Installed=Receipt.Stock;
        JacketCm=Receipt.LengthCm;
        Mark={Id,1};
        return true;
    }

    template<class Owner>
    bool Join(Stamp Expected,int Side,int Number,std::uint32_t Id,Flex::Point At,Owner& Host)
    {
        if (!Address(Side,Number) || !IsJoint(Id) || Mark!=Expected || !Route.Count ||
            Mark.Revision==std::numeric_limits<std::uint64_t>::max() ||
            Route.Pins[Side ? Route.Count : 0].Stud || Tails[Side][Number-1].PartId ||
            Tails[1-Side][Number-1].PartId==Id) return false;
        const Layout Empty{};
        if (!Live(Expected,Empty,Host)) return false;
        Tail Added{Id,0,0.,At};
        if (Resolve(Empty,Side,Number,Added,Host)<0) return false;
        Tails[Side][Number-1]=Added;
        ++Mark.Revision;
        return true;
    }

    // Side 0 is A, side 1 is B. Disconnect explicitly with PartId=Pin=0.
    template<class Owner>
    bool Set(Stamp Expected,const Layout& L,int Side,int Number,std::uint32_t PartId,int Pin,Owner& Host)
    {
        if (!Address(Side,Number) || !Live(Expected,L,Host) ||
            Mark.Revision==std::numeric_limits<std::uint64_t>::max()) return false;
        if (Route.Pins[Side ? Route.Count : 0].Stud) return false;
        auto& Old=Tails[Side][Number-1];
        if (IsJoint(PartId)) return false;
        Tail Next{PartId,Pin};
        if (!PartId)
        {
            if (Pin || !Old.PartId) return false;
        }
        else
        {
            const auto& Other=Tails[1-Side][Number-1];
            if (Old.PartId || (Other.PartId==PartId && Other.Pin==Pin) ||
                Resolve(L,Side,Number,Next,Host)<0) return false;
        }
        Old=Next;
        ++Mark.Revision;
        return true;
    }

    // Append Links() to the device branches. Chain output Pins into the
    // next cable's FirstFreePin. A loose end gets its own floating node.
    // Reject overflow rather than grounding, merging or dropping a core.
    template<class Owner>
    bool Branches(Stamp Expected,const Layout& L,Owner& Host,Wiring& Out,int FirstFreePin=-1) const
    {
        Pins Nodes{};
        if (!ResolveAll(Expected,L,Host,Nodes)) return false;
        Wiring W;
        W.Pins=FirstFreePin==-1 ? 2*L.Count : FirstFreePin;
        if (W.Pins<2*L.Count || W.Pins>Copper::NetworkDC::Pins) return false;
        for (int I=0;I<Installed.Count;++I)
        {
            // Only Train maps shared crimp IDs across multiple runs.
            if (IsJoint(Tails[0][I].PartId) || IsJoint(Tails[1][I].PartId)) return false;
            const int A=Nodes[0][I]<0 ? W.Pins++ : Nodes[0][I];
            const int B=Nodes[1][I]<0 ? W.Pins++ : Nodes[1][I];
            const double R=.01*CutCm(I+1)*Copper::OhmsPerM(Gauge(I+1));
            if (!Copper::FiniteValue(R) || R<1.e-6 || R>1.e6 || A==B) return false;
            W.Edges[W.Count++]={A,B,R};
        }
        W.Pins+=W.Pins%2; // StorageDC consumes pairs
        if (W.Pins>Copper::NetworkDC::Pins) return false;
        Out=W;
        return true;
    }
};
}
