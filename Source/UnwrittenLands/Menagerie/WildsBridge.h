#pragma once

#include "Meeting.h"
#include "Homestead/HomeIntent.h"

namespace Menagerie
{
// Borrow the same ALivingWilds census, AIsland and exact, owner-admitted
// FWildSite from Sense. The owner decides whether this is a domestic site.
// Never discover dogs by treating an existing wild species as a dog.
template<class Host,class Land,class Census>
Window Bind(const Host& WildsOwner,const Land& Island,const Census& Survey,int Index,
            Home Admitted,Key Sequence,bool Enabled)
{
    if (!WildsOwner.HasAuthority() || !Island.HasAuthority() || !Island.Ready ||
        !Island.GetWorld() || Island.GetWorld()!=WildsOwner.GetWorld() ||
        FullId(Island.WorldId)!=Admitted.World || FullId(Survey.World)!=Admitted.World ||
        Island.Digest!=Admitted.Terrain || Survey.Terrain!=Island.Digest ||
        Survey.Revision!=Island.AuthoredRevision || Survey.Recipe!=Island.Recipe.Version ||
        !Survey.Sites.IsValidIndex(Index) || Survey.Sites[Index].Key!=Admitted.Site)
        return {};
    return {Admitted,Sequence,true,Enabled};
}

// Horizontal mill frame only. Caller resolves the same floor, full
// Identity::FProfile::Player and privacy before offering a visitor. An
// unresolved player still occupies space, without a greeting or memory.
// Entry can run with no active bodies. Re-sample for each Sense afterward.
template<class World,class Site,class Walker>
bool Observe(World& Scene,const Site& Patch,const Walker& Person,const Meeting& Active,
             double Now,Guid Player,Key Visit,bool Interested,Visitor& Out)
{
    Out={};
    const auto& F=Patch.Forward;
    const auto& O=Patch.Origin;
    const auto& P=Person.Feet;
    if (!(std::abs(F.X*F.X+F.Y*F.Y-1.)<.0001 && std::abs(F.Z)<.0001 &&
          std::abs(P.Z-O.Z)<75.) || !std::isfinite(Now) || !Patch.Key) return false;
    const double X=(P.X-O.X)*.01,Y=(P.Y-O.Y)*.01;
    const XY LocalFeet{X*F.X+Y*F.Y,Y*F.X-X*F.Y};
    if (!Local(LocalFeet)) return false;
    Out={LocalFeet,Person.Speed,Person.StillFor,0,Player,Visit,Interested};
    if (!Interested || Player==Guid{} || !Visit) return true;
    for (int I=0; I<2; ++I)
    {
        const auto* D=Active.Find(Wilds::Member(Patch.Key,I));
        if (!D || (D->Feet-LocalFeet).Size2()>36.) continue;
        auto Eye=O;
        Eye.X+=100.*(F.X*D->Feet.X-F.Y*D->Feet.Y);
        Eye.Y+=100.*(F.Y*D->Feet.X+F.X*D->Feet.Y);
        Eye.Z+=48.-17.*D->Cues.Down; // flat-floor proxy eye, replace with rig sample
        if (!Person.SightBlocked(Scene,Eye,Patch.Key,Now)) Out.SeenBy|=1u<<I;
    }
    return true;
}

// Call on the already selected Touchstone target. Matched must include
// the current world, connection, use focus, free hand and fitted pose.
// Do not issue tickets, reserve hands, or bind a second input stack here.
inline bool Offer(Visitor& V,Word Target,double BodyCm,bool Clear,bool Matched,
                  Guid CurrentTicket={},bool Begin=false)
{
    V.Target=0; V.Ticket={}; V.Begin=V.ReachClear=false;
    if (!Matched || !Target || !V.Interested || V.Player==Guid{} || !V.Visit ||
        HomeIntent::Reach(BodyCm,Clear,false)!=EHomeBlock::None) return false;
    V.Target=Target;
    V.ReachClear=true;
    V.Ticket=CurrentTicket;
    V.Begin=Begin && CurrentTicket!=Guid{};
    return true;
}
}
