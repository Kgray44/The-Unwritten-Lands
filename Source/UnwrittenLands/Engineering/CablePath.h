#pragma once
#include "CableRoll.h"
#include <variant>

namespace Ingenuity::Forge::Cable
{
struct Surface
{
    Support Mount{}; // actual impact point on an owner-resolved surface
    Flex::Point Normal{};
    bool Tree=false;
    bool operator==(const Surface&) const=default;
};
struct Pivot
{
    Surface Hit{};
    Flex::Point At{}; // centre of the insulated run
    bool Clip=false;
    // Only an end of a severed span may hang straight down under its
    // remaining support. No surface, clip or ground rights at that end.
    bool Hanging=false;
    // The surviving end of a cut post-to-post wire. Never a terrain clip.
    std::uint32_t Stud=0;
    int PostPin=0;
    bool Signal=false;
    double SleeveCm=0.;
    bool operator==(const Pivot&) const=default;
};
inline bool Seat(const Surface& Hit,double RadiusCm,Pivot& Out)
{
    using Flex::ContactDetail::FiniteCm;
    const auto N=Hit.Normal;
    if (!Hit.Mount.Id || !Hit.Mount.Revision || !FiniteCm(Hit.Mount.At) || !FiniteCm(N) ||
        std::abs(N.Dot(N)-1.)>1.e-5 || !FiniteCm(RadiusCm) || RadiusCm<=0.) return false;
    const bool Clip=Hit.Tree || N.Z<.70711;
    // Clip saddle stands 7.5 mm clear of the bark, wall or ceiling.
    const auto At=Hit.Mount.At+N*((RadiusCm+(Clip ? .75 : 0.))/N.Size());
    if (!FiniteCm(At)) return false;
    Out={Hit,At,Clip};
    return true;
}

// Placement record only. One runtime strand per span regardless of core
// count. The owner resolves live terrain contacts after the initial seed.
struct Path
{
    using Material=std::variant<Copper::Grade,Recipe>;
    static constexpr int Max=16,Links=12;
    std::uint64_t Ticket=0,Revision=0;
    Material Stock=Copper::Grade::Standard;
    int Count=0;
    std::array<Pivot,Max+1> Pins{};
    std::array<double,Max> LengthCm{};
    // Preserve fitted ferrules, including any attached lead length, when
    // the remaining section changes direction after a physical cut.
    std::array<Flex::Point,2> Exit{};
    // Optional world-space support for soft, unfastened spans. Retain the
    // actual material stations so a cut through a bend charges the right
    // length even after the shared strand has moved under contact.
    struct Bed
    {
        std::array<Flex::Point,Links+1> Nodes{};
        bool Adjusted=false;
        double Distance(int Link,double T) const
        {
            double D=0.;
            for (int J=0;J<=Link;++J) D+=(Nodes[J+1]-Nodes[J]).Size()*(J==Link ? T : 1.);
            return D;
        }
    };
    std::array<std::shared_ptr<const Bed>,Max> Beds{};
    bool Plain(int I) const {return !Pins[I].Clip && !Pins[I].Stud && !Pins[I].Hanging;}
    bool operator==(const Path&) const=default;
    // Only a severed jumper can have one end fixed directly on a terminal.
    const Pivot* Socket() const
    {
        if (Count!=1) return nullptr;
        return Pins[0].Stud ? &Pins[0] : Pins[1].Stud ? &Pins[1] : nullptr;
    }
    // Geometry reuse only. Never authorizes an edit or skips a clearance check.
    bool SameSpan(const Path& Other,int I) const
    {
        return Ticket && Ticket==Other.Ticket && I>=0 && I<Max && I<Count && I<Other.Count &&
            Stock==Other.Stock && Beds[I]==Other.Beds[I] && LengthCm[I]==Other.LengthCm[I] &&
            Pins[I]==Other.Pins[I] && Pins[I+1]==Other.Pins[I+1];
    }
    double RadiusCm() const
    {
        if (const auto* G=std::get_if<Copper::Grade>(&Stock)) return Copper::StockFor(*G).RadiusCm();
        return std::get<Recipe>(Stock).RadiusCm();
    }
    double TotalCm() const
    {
        double Total=Socket() ? Socket()->SleeveCm : 0.;
        if (Count>=0 && Count<=Max) for (int I=0;I<Count;++I) Total+=LengthCm[I];
        return Total;
    }
    bool Valid() const
    {
        const double R=RadiusCm();
        if (!Ticket || !Revision || Count<1 || Count>Max || R<=0.) return false;
        for (auto V:Exit) if (!Flex::ContactDetail::FiniteCm(V)) return false;
        for (int I=0;I<=Count;++I)
        {
            const auto& Pin=Pins[I];
            if ((Pin.PostPin || Pin.Signal || Pin.SleeveCm!=0.) && !Pin.Stud) return false;
            if (Pin.Stud)
            {
                if (Count!=1 || Pins[1-I].Stud || !std::holds_alternative<Copper::Grade>(Stock) ||
                    Pin.Clip || Pin.Hanging || Pin.Hit.Tree || Pin.PostPin<0 || Pin.PostPin>1 ||
                    !Pin.Hit.Mount.Id || !Pin.Hit.Mount.Revision || !(Pin.SleeveCm>=1.65 && Pin.SleeveCm<=10.5) ||
                    Pin.Hit.Mount.At+Pin.Hit.Normal*Pin.SleeveCm!=Pin.At ||
                    !Flex::ContactDetail::FiniteCm(Pin.At) || !Flex::ContactDetail::FiniteCm(Pin.Hit.Normal) ||
                    std::abs(Pin.Hit.Normal.Dot(Pin.Hit.Normal)-1.)>1.e-5) return false;
            }
            else if (Pin.Hanging)
            {
                if ((I!=0 && I!=Count) || Pin.Clip || Pin.Hit.Tree || !Pin.Hit.Mount.Id ||
                    Pin.Hit.Mount.Revision || Pin.Hit.Mount.At!=Pin.At ||
                    Pin.Hit.Normal!=Flex::Point{0.,0.,1.} || !Flex::ContactDetail::FiniteCm(Pin.At)) return false;
                const auto& Fix=Pins[I ? I-1 : 1];
                if (Fix.Hanging || (!Fix.Clip && !Fix.Stud) ||
                    Pin.At!=Fix.At-Flex::Point{0.,0.,LengthCm[I ? I-1 : 0]}) return false;
            }
            else
            {
                Pivot Expected;
                if (!Seat(Pin.Hit,R,Expected) || Expected!=Pin) return false;
            }
            if (I==0) continue;
            if (const auto& Rest=Beds[I-1])
            {
                if (!Plain(I-1) || !Plain(I) || Rest->Nodes.front()!=Pins[I-1].At ||
                    Rest->Nodes.back()!=Pin.At) return false;
                for (int J=1;J<=Links;++J)
                    if (!Flex::ContactDetail::FiniteCm(Rest->Nodes[J]) ||
                        !((Rest->Nodes[J]-Rest->Nodes[J-1]).Size()>1.e-6)) return false;
                if (std::abs(Rest->Distance(Links-1,1.)-LengthCm[I-1])>1.e-5) return false;
            }
            const double Span=(Pins[I].At-Pins[I-1].At).Size(),Paid=LengthCm[I-1];
            if (!(Span>2.*R && Flex::ContactDetail::FiniteCm(Paid) &&
                  (Paid>=Span || ((Pins[I].Hanging || Pins[I-1].Hanging) && Span-Paid<1.e-7)) && Paid<=Roll::MaxSpanCm)) return false;
        }
        return true;
    }
    bool Seed(int Index,Flex::Span<Links>& Body) const
    {
        if (Index<0 || Index>=Count || !Valid()) return false;
        return Shape(Index,Body);
    }
    template<class Owner>
    bool Present(Owner& Host,int I) const
    {
        if (Pins[I].Stud)
        {
            if constexpr (requires {Host.CurrentStud(Pins[I]);}) return Host.CurrentStud(Pins[I]);
            else return false;
        }
        if (!Pins[I].Hanging) return Host.Current(Pins[I].Hit);
        if constexpr (requires {Host.FreeTip(Pins[I]);}) return Host.FreeTip(Pins[I]);
        else return false;
    }
    template<class Owner>
    bool Check(Owner& Host) const
    {
        if (!Valid()) return false;
        for (int I=0;I<=Count;++I) if (!Present(Host,I)) return false;
        const double R=RadiusCm();
        if (const auto* Post=Socket())
            if (!Host.Clear(Post->Hit.Mount.At,Post->At,R)) return false;
        Flex::Span<Links> Body;
        for (int I=0;I<Count;++I)
        {
            if constexpr (requires {Host.Kept(*this,I);})
                if (const auto* Live=Host.Kept(*this,I))
                {
                    for (int J=1;J<=Links;++J)
                        if (!Host.Clear(Live->Nodes[J-1],Live->Nodes[J],R)) return false;
                    continue;
                }
            if (!Shape(I,Body)) return false;
            for (int J=1;J<=Links;++J)
                if (!Host.Clear(Body.Nodes[J-1],Body.Nodes[J],R)) return false;
        }
        return true;
    }
private:
    bool Shape(int Index,Flex::Span<Links>& Body) const
    {
        const auto& A=Pins[Index];
        const auto& B=Pins[Index+1];
        // Ground slack starts in the tangent plane. A suspended span
        // starts under gravity. The host checks the actual curved jacket.
        Flex::Point Bow{0.,0.,-980.665};
        if (!A.Clip && !B.Clip && !A.Stud && !B.Stud)
            Bow=Flex::ContactDetail::Cross(A.Hit.Normal+B.Hit.Normal,B.At-A.At);
        Body={};
        if (!Body.Advance(0.,A.At,B.At,LengthCm[Index],Bow)) return false;
        if (Beds[Index])
        {
            Body.Nodes=Beds[Index]->Nodes;
            Body.Park();
        }
        for (auto P:Body.Nodes) if (!Flex::ContactDetail::FiniteCm(P)) return false;
        return std::abs(Body.ArcCm()-LengthCm[Index])<1.e-5;
    }
};

// Serialized host callbacks Current(Surface) and Clear(A,B,RadiusCm)
// are read-only. Install(ticket, const Path&) commits the entire route
// including all clips or returns false without installing anything.
class Draft
{
    using Ticket=std::uint64_t;
    Path Route{};
    Ticket Last=0;
    double Balance=0.;
    const void* Bound=nullptr;
    bool Publishing=false;
    bool Owns(Ticket Key,const void* Owner) const
    {
        return !Publishing && Key && Key==Route.Ticket && Owner==Bound;
    }
    void Reset()
    {
        const auto Stock=Route.Stock;
        Route={};
        Route.Stock=Stock;
        Bound=nullptr;
    }
    template<class Owner>
    bool Publish(const Path& Cut,Owner& Host)
    {
        Publishing=true;
        const bool Accepted=Host.Install(Cut.Ticket,Cut);
        Publishing=false;
        if (!Accepted) return false;
        Balance-=Cut.TotalCm();
        Reset();
        return true;
    }
public:
    Draft(Path::Material Stock,double StockCm)
    {
        Route.Stock=Stock;
        if (Route.RadiusCm()>0. && Flex::ContactDetail::FiniteCm(StockCm) && StockCm>0.) Balance=StockCm;
    }
    Draft(const Draft&)=delete;
    Draft& operator=(const Draft&)=delete;
    const Path& Read() const {return Route;}
    const Path& Laid() const {return Route;}
    double RemainingCm() const {return Balance-Route.TotalCm();}
    template<class Owner>
    bool Begin(Ticket Key,const Surface& Hit,Owner& Host)
    {
        Pivot First;
        if (Route.Ticket || Key<=Last || Balance<=2.*Route.RadiusCm() ||
            !Seat(Hit,Route.RadiusCm(),First) || !Host.Current(Hit)) return false;
        Bound=std::addressof(Host);
        Route.Ticket=Last=Key;
        Route.Revision=1;
        Route.Pins[0]=First;
        return true;
    }
    template<class Owner>
    bool Preview(Ticket Key,const Surface& Hit,double SlackCm,Owner& Host,Path& Out) const
    {
        if (!Owns(Key,std::addressof(Host)) || Route.Count>=Path::Max ||
            !Flex::ContactDetail::FiniteCm(SlackCm) || SlackCm<0.) return false;
        auto Next=Route;
        const int I=Next.Count++;
        if (!Seat(Hit,Route.RadiusCm(),Next.Pins[I+1])) return false;
        Next.LengthCm[I]=(Next.Pins[I+1].At-Next.Pins[I].At).Size()+SlackCm;
        ++Next.Revision;
        if constexpr (requires {Host.Drape(Next,I,Balance);})
            if (SlackCm==0. && !Host.Drape(Next,I,Balance)) return false;
        if (Next.TotalCm()>Balance || !Next.Check(Host)) return false;
        Out=Next;
        return true;
    }
    template<class Owner>
    bool Place(Ticket Key,const Surface& Hit,double SlackCm,Owner& Host)
    {
        Path Next;
        if (!Preview(Key,Hit,SlackCm,Host,Next)) return false;
        Route=Next;
        return true;
    }
    template<class Owner>
    bool Replace(const Path& Before,const Path& After,Owner& Host)
    {
        if (!Owns(Before.Ticket,std::addressof(Host)) || Before!=Route || After.Ticket!=Route.Ticket ||
            After.Revision!=Route.Revision+1 || After.Stock!=Route.Stock || After.Pins[0]!=Route.Pins[0] ||
            After.TotalCm()>Balance) return false;
        for (int I=0;I<=Route.Count;++I) if (!Host.Current(Route.Pins[I].Hit)) return false;
        if (!After.Check(Host)) return false;
        Route=After;
        return true;
    }
    template<class Owner>
    bool Finish(Ticket Key,const Surface& Hit,double SlackCm,Owner& Host)
    {
        Path Next;
        return Preview(Key,Hit,SlackCm,Host,Next) && Publish(Next,Host);
    }
    template<class Owner>
    bool Finish(Ticket Key,Owner& Host)
    {
        return Owns(Key,std::addressof(Host)) && Route.Check(Host) && Publish(Route,Host);
    }
    bool Cancel(Ticket Key)
    {
        if (Publishing || !Key || Key!=Route.Ticket) return false;
        Reset();
        return true;
    }
};
}
