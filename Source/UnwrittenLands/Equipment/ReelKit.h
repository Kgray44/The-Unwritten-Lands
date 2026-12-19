#pragma once
#include "../Engineering/ReelAssembly.h"

// The first four positions are mounts. The other five are individual
// pieces held by this owner. Never derive the spare list from the loadout.
namespace ReelHost
{
namespace R=Ingenuity::Reel;
using R::Id;
struct Kit
{
    R::Build Installed{};
    std::array<R::Part,5> Loose{};
    bool operator==(const Kit&) const=default;
    std::array<R::Part,9> Items() const
    {
        return {Installed.Driver,Installed.Driven,Installed.Spool,Installed.Line,
            Loose[0],Loose[1],Loose[2],Loose[3],Loose[4]};
    }
    bool Valid() const
    {
        if (Installed.Owner==Installed.Device ||
            R::Inspect(R::Field(),Installed).State!=R::Result::Ready) return false;
        const auto Pieces=Items();
        for (size_t I=0;I<Pieces.size();++I)
        {
            const auto P=Pieces[I];
            if (I>=4 && P==R::Part{}) continue; // An empty tray position stays empty.
            if (!P.Instance || P.Instance==Installed.Device || P.Instance==Installed.Owner ||
                !(P==R::Make(P.Instance,P.Definition))) return false;
            switch (P.Definition)
            {
            case 30:case 18: if (I<4 && I!=0) return false; break;
            case 60:case 72: if (I<4 && I!=1) return false; break;
            case 10:case 11: if (I<4 && I!=2) return false; break;
            case 20:case 21:case 23: if (I<4 && I!=3) return false; break;
            default:return false;
            }
            for (size_t J=0;J<I;++J)
                if (Pieces[J].Instance==P.Instance || Pieces[J].Definition==P.Definition) return false;
        }
        return true;
    }
    static Kit Issue(Id Owner,Id Device,std::array<Id,9> Keys)
    {
        return {R::Stock(Device,Owner,{Keys[0],Keys[1],Keys[2],Keys[3]},R::Field().Chassis.EnergyCapacityJ),
            {R::Make(Keys[4],18),R::Make(Keys[5],72),R::Make(Keys[6],11),
             R::Make(Keys[7],23),R::Make(Keys[8],21)}};
    }
};
// Whichever assembly wins, a position bookmark cannot charge the tool.
inline double Remaining(double LiveJ,double SavedJ)
{
    return std::min(LiveJ,SavedJ);
}
struct Order
{
    Id Driver,Driven,Spool,Line;
};

// Only instance IDs cross the command boundary. Rebuild the selection
// from owned inventory on preview AND commit. A pair moves together.
inline R::Report Exchange(const Kit& Source,Order Pick,Kit& Out)
{
    using namespace Ingenuity::Reel;
    const auto& B=Source.Installed;
    auto Reject=[](const char* Why){Report Reply;Reply.Why=Why;return Reply;};
    if (!Source.Valid()) return Reject("Check your equipment");
    const bool Pair=B.Driver.Instance!=Pick.Driver || B.Driven.Instance!=Pick.Driven;
    const bool DrumChanged=B.Spool.Instance!=Pick.Spool;
    const bool CordChanged=B.Line.Instance!=Pick.Line;
    if (int(Pair)+int(DrumChanged)+int(CordChanged)!=1) return Reject("Select one change");
    Kit Next=Source;
    const auto Take=[&](Id Key,Part Removed)
    {
        for (auto& P:Next.Loose)
            if (Key && P.Instance==Key)
            {
                const Part Held=P;
                P=Removed;
                return Held;
            }
        return Part{};
    };
    Selection Edit;
    if (Pair) Edit={Slot::Pair,Take(Pick.Driver,B.Driver),Take(Pick.Driven,B.Driven)};
    else if (DrumChanged) Edit={Slot::Drum,Take(Pick.Spool,B.Spool),{}};
    else Edit={Slot::Cord,Take(Pick.Line,B.Line),{}};
    const auto Check=Preview(Field(),B,Edit,Next.Installed);
    if (Check.State!=Result::Ready) return Check;
    if (!Next.Valid()) return Reject("Wrong mount or missing part");
    Out=Next;
    return Check;
}

// One ticket authorizes either a trial on the installed machine or a
// refit, never both. Context is resolved from the live host each time.
struct Access
{
    Id Actor=0,Binding=0,Session=0;
    bool Idle=false;
    bool operator==(const Access&) const=default;
};
struct Offer
{
    Access At{};
    Id Token=0;
    Kit Seen{};
    Order Pick{};
    bool Take(const Access& Now,Id Ticket,const Kit& Current)
    {
        if (!Token || Token!=Ticket || At!=Now || !Now.Idle || !At.Session ||
            !At.Binding || At.Actor!=Current.Installed.Owner || Current!=Seen) return false;
        Token=0;
        return true;
    }
    R::Report Pull(const Access& Now,Id Ticket,Kit& Current)
    {
        if (!Take(Now,Ticket,Current) || !Current.Valid()) return {};
        auto Result=R::Trial(R::Field(),Current.Installed);
        if (Result.State!=R::Result::Ready) return Result;
        if (!(Result.InputJ>0. && Result.InputJ<=Current.Installed.EnergyJ &&
              Result.DistanceM==R::TrialM && Result.Seconds>0.)) return {};
        Current.Installed.EnergyJ-=Result.InputJ;
        return Result;
    }
    bool Fit(const Access& Now,Id Ticket,Kit& Current)
    {
        Kit Next;
        if (!Take(Now,Ticket,Current) || Exchange(Current,Pick,Next).State!=R::Result::Ready) return false;
        Current=Next;
        return true;
    }
};
}
