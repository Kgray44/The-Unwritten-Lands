#pragma once

#include "Curtain.h"
#if __has_include("../Fellowship/Visit.h")
#include "../Fellowship/Visit.h"
#else
#include <Fellowship/Visit.h>
#endif

namespace Hearth
{
// The presentation owner supplies only these impersonal appearances. Even
// an open album or a framed photograph has no readable image on this route.
// A page always needs Touchstone and Keepsake on the separate reading path.
enum class Appearance : Byte { Hidden, Book, Album, Curtain, Planter, BlankFrame, Candle };
struct RelativePose
{
    double X{},Y{},Z{},Cos{},Sin{};
    bool operator==(const RelativePose&) const = default;
};
struct Ornament
{
    Appearance Look{};
    RelativePose Pose{};
    double Width{},Depth{},Height{};
    Byte Draw{};
    bool operator==(const Ornament&) const = default;
};

// A full replacement on the already authenticated, ordered owner channel.
// All measurements are relative to the replicated window. Never send the
// save payload, controller, object handles, grants or private item labels.
// Clear the display on an empty view, travel, disconnect or a session change.
struct RoomView
{
    bool Visible{},DoorOpen{},Lit{};
    std::array<bool,2> Occupied{};
    std::array<RelativePose,2> Seats{};
    RelativePose Table{},Door{},Fire{};
    Byte Count{};
    std::array<Ornament,12> Items{};
    bool operator==(const RoomView&) const = default;
};

// Game thread. Resolve the controller, policy, site mapping and accepted
// generation afresh. Observation never implies edit, Sit or page access.
// No check of the viewer's path is needed to see a furnished room through
// an open window. An obstructed exit must still prevent new uses and edits.
template<class Kind,class Controller,class Land,class Home,class Id,class Vector,class Bounds,class Owner>
RoomView ObserveRoom(const Fellowship::Visit& Visit,Fellowship::Link From,const Fellowship::Grant& Current,
    const Fellowship::Descriptor& Live,const Controller& Peer,const Land& Island,const Home& Homes,
    const Links<Id>& Room,Vector Origin,Bounds Size,Owner& Contents)
{
    if (!Room.Valid() || Live.Land.Id!=ToGuid(Room.World) ||
        !Fellowship::CompanionReady(Peer,Island,Live.Land) ||
        !Visit.Allows(From,Live,Current,Fellowship::Right::Observe,Contents.SiteKey(ToGuid(Room.Site))) ||
        Contents.Generation()!=Live.Generation || Contents.Serial()!=Homes.State().Serial) return {};
    Corner C;
    if (!Read<Kind>(Homes,Room,Origin,Size,C)) return {};
    const auto& A=Contents.Current();
    Display D;
    if (A.Room!=RecordLinks(Room) || !WellFormed(A) || !Contents.Matches(A.Room) ||
        !Detail::ResolveDisplay(A,Contents,D).Ready()) return {};
    const auto& State=Homes.State();
    const auto& Window=*State.Find(Room.Window);
    const auto Facing=Window.Facing().Vector();
    const Box Axis{Window.At.X,Window.At.Y,1.,1.,Facing.X,Facing.Y};
    auto Relative=[&](Box B,double Z)
    {
        const auto P=Local(Axis,{B.X,B.Y});
        return RelativePose{P.X,P.Y,Z-Window.At.Z,
            Axis.Cos*B.Cos+Axis.Sin*B.Sin,Axis.Cos*B.Sin-Axis.Sin*B.Cos};
    };
    RoomView Out;
    Out.DoorOpen=C.DoorOpen;
    Out.Lit=State.Find(Room.Fire)->Active;
    Out.Table=Relative(C.Table,State.Find(Room.Table)->At.Z);
    Out.Fire=Relative(C.Fire,State.Find(Room.Fire)->At.Z);
    Out.Door=Relative(C.Door,State.Find(Room.Door)->At.Z);
    for (unsigned I=0;I<2;++I)
    {
        Out.Seats[I]=Relative(C.Chairs[I],State.Find(Room.Chairs[I])->At.Z);
        Out.Occupied[I]=C.Claims[I].Held;
    }
    std::array<bool,12> Shown{};
    for (unsigned I=0;I<A.Count;++I)
    {
        const auto& P=A.Items[I];
        const auto Look=Contents.PublicLook(P.Item,From);
        if (Look==Appearance::Hidden || Look>Appearance::Candle ||
            (Look==Appearance::Curtain)!=(P.How==Mount::Rod)) continue;
        // A hidden supporting book must not leave its stack hanging in air.
        bool Supported=!P.Under;
        for (unsigned J=0;J<I;++J) if (A.Items[J].Item==P.Under) Supported=Shown[J];
        if (!Supported) continue;
        const auto& Part=D[I];
        Out.Items[Out.Count++]={Look,Relative(Part.Foot,Part.Bottom),2.*Part.Foot.HalfX,
            2.*Part.Foot.HalfY,Part.Top-Part.Bottom,P.Draw};
        Shown[I]=true;
    }
    Out.Visible=true;
    return Out;
}
}
