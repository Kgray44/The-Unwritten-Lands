#pragma once
#include "Brakes.h"

namespace Verdant::Biosphere::Woodland
{
// Read-only, synchronous view of the current, complete mixed stand. Lifetime,
// edition, live ground, water, oversized prior discs, rocks, edits, wildlife
// and any later event grants stay with the owner. Rebuild this borrowed view
// when the token changes. Never query it after the contributing plans retire.
struct Rights
{
    const Canopy& Trees;
    const World& Land;
    std::uint64_t Token;
    const Regeneration& Prior;
    const Thicket& Shrubs;
    const AdvanceGrowth& Young;
    const DryShade& Beds;
    const Brakes& FloorPlan;

    static constexpr double Limit=4.5;

    friend class Sprays;
    friend class CanopyLayer;
    struct Neighbours
    {
        double Room=10.,RootRoom=10.;
        unsigned Adults=0;
    };
    bool Current() const
    {
        return Token && FloorPlan.Wood && FloorPlan.Ready() &&
            FloorPlan.Current(Trees,Land,Token,Prior,Shrubs,Young,Beds);
    }

    // Room is the distance to the closest padded edge within the search
    // radius. Use only to compare radii up to 4.5 m. Include all decorative
    // tree crowns. Count physical neighbours independently of display LOD.
    std::optional<Neighbours> Nearby(double x,double y) const
    {
        if (!Current() || !Inside(x,y)) return {};
        return Stand(Trees,x,y);
    }
private:
    friend class GapSaplings;
    bool OpenFloor(double x,double y,double edge) const
    {
        return FloorPlan.OpenFloor(Prior,Shrubs,Young,Beds,x,y,edge);
    }
    static double Foot(const Stem& tree)
    {
        const auto& art=*TreeArt::Find(tree.Form);
        const bool solid=art.Intent==TreeArt::Collision::ExistingProxy;
        return (solid ? std::max(1.15,art.RootM) : art.RootM)*tree.Scale;
    }
    static Neighbours Stand(const Canopy& trees,double x,double y)
    {
        Neighbours result;
        Visit(trees,x,y,[&](const Stem& tree,double distance,double crown){
            result.Room=std::min(result.Room,distance-crown);
            result.RootRoom=std::min(result.RootRoom,distance-Foot(tree));
            result.Adults+=TreeArt::Find(tree.Form)->Intent==TreeArt::Collision::ExistingProxy;
        });
        return result;
    }

public:
    // Low debris may pass under an overlapping crown only when the owner
    // certifies separation from every rigid and moving part above the root.
    // Stand::ClearanceM alone does not cover dead branches. Hold 1.15 m
    // scaled on all physical trees to retain the original hillside right.
    template<class Clearance>
    std::optional<bool> ClearLow(double x,double y,double radius,const Clearance& clearAbove) const
    {
        if (!Current() || !Inside(x,y) || !(radius>0. && radius<=Limit)) return {};
        if (!FloorPlan.OpenFloor(Prior,Shrubs,Young,Beds,x,y,radius)) return false;
        return Space(Trees,x,y,radius,clearAbove);
    }
private:
    template<class Clearance>
    static std::optional<bool> Space(const Canopy& trees,double x,double y,double radius,const Clearance& clearAbove)
    {
        bool blocked=false,unknown=false;
        Visit(trees,x,y,[&](const Stem& tree,double distance,double crown){
            if (distance<=radius+Foot(tree)) blocked=true;
            else if (!blocked && distance<=radius+crown)
            {
                const std::optional<bool> ok=clearAbove(tree);
                if (!ok) unknown=true;
                else if (!*ok) blocked=true;
            }
        });
        if (blocked) return false;
        if (unknown) return {};
        return true;
    }
private:
    template<class Read>
    static void Visit(const Canopy& trees,double x,double y,const Read& sample)
    {
        static_assert(InfluenceM==8.);
        static_assert([]{
            for (const auto& a:TreeArt::Forms)
                if (a.Intent!=TreeArt::Collision::RequiresAuthority && a.MaxScale*a.CrownM+Limit>10.)
                    return false;
            return true;
        }());
        for (int j=Canopy::Cell(y-10.);j<=Canopy::Cell(y+10.);++j)
        for (int i=Canopy::Cell(x-10.);i<=Canopy::Cell(x+10.);++i)
        for (int k=trees.Heads[j*Canopy::Side+i];k>=0;k=trees.Parents[k].Next)
        {
            const auto& p=trees.Parents[k];
            const double dx=x-p.Tree.X,dy=y-p.Tree.Y,d2=dx*dx+dy*dy;
            if (d2>100.) continue;
            sample(p.Tree,std::sqrt(d2),p.Crown);
        }
    }
public:
    // True only when the entire incoming radius, including motion and
    // separation, is free of earlier reservations. Unknown is distinct from
    // a real veto. Never convert the optional itself to a clearance boolean.
    std::optional<bool> Clear(double x,double y,double radius) const
    {
        if (!(radius>0. && radius<=Limit)) return {};
        const auto nearTrees=Nearby(x,y);
        if (!nearTrees) return {};
        return nearTrees->Room>radius &&
            FloorPlan.OpenFloor(Prior,Shrubs,Young,Beds,x,y,radius);
    }
private:
    static bool Inside(double x,double y)
    {
        // All occupancy bins are valid including the two-cell search halo.
        return std::abs(x)<500. && std::abs(y)<500.;
    }
};
}
