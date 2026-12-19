#pragma once
#include "WildHerd.h"
#include "WildBark.h"
#include "../Verdant/Journey.h"
#include "../Verdant/Biosphere/Woodland.h"

namespace Wilds::Understory
{
namespace Woods=Verdant::Biosphere::Woodland;
namespace Journeys=Verdant::CoveSelection;
using Bands=std::array<int,3>;
struct Range
{
    Species Kind;
    Bands Limit;
    double SpacingM;
};
using Ranges=std::array<Range,3>;

// Retain the landing census. Spread additional families, refuges and
// climbing trees through the near woods, middle slopes and outer stands.
inline Ranges Balance(std::uint32_t digest)
{
    if (digest==Journeys::Wildwood.Digest)
        return {{{Deer,{1,1,2},105.},{Rabbit,{4,5,6},38.},{Squirrel,{8,11,14},28.}}};
    if (digest==Journeys::Corrie.Digest)
        return {{{Deer,{1,2,2},100.},{Rabbit,{5,6,7},36.},{Squirrel,{6,8,10},30.}}};
    if (digest==Journeys::Ridge.Digest)
        return {{{Deer,{1,1,1},116.},{Rabbit,{6,7,8},34.},{Squirrel,{7,9,11},30.}}};
    return {};
}

struct Choice
{
    Woods::Stem Tree;
    std::uint32_t Key;
    double X,Y,Heading;
};

inline constexpr double RefugeM=3.;
inline bool Fits(Species kind,const SiteConditions& c)
{
    if (kind==Squirrel) return Fitness(Squirrel,c)>=.09;
    if (kind==Deer) return c.Slope<.27 && Fitness(Deer,c)>=.075;
    return kind==Rabbit && c.Slope<.25 && Fitness(Rabbit,c)>=.071;
}

inline bool Spaced(Species kind,double spacing,Species other,double d2)
{
    const double gap=kind==other?spacing:kind==Deer || other==Deer?7.:
        kind==Squirrel && other==Thrush?2.4:2.;
    return d2>=gap*gap;
}

inline std::optional<Bark::Hold> FirstGrip(std::uint32_t key,double front,bool extra)
{
    for (int i=0;i<14;++i)
    {
        const Bark::Hold grip{front+.39*(i%2?1.:-1.)*((i+1)/2),60.+37.*PathUnit(key,i,285u)};
        if (!Bark::Clear(grip) ||
            Bark::Choose(key,1,grip,grip,true,false,front+.5*Herd::Circle).Distance<12.) continue;
        if (extra)
        {
            // A branch can shift the initial grip around the bole. Test
            // approaching its actual position from the front and both sides.
            bool escape=true;
            for (const double shift:{0.,-.78,.78})
                if (Bark::Choose(key,1,grip,grip,true,false,grip.Angle+.5*Herd::Circle+shift).Distance<12.)
                    {escape=false;break;}
            if (!escape) continue;
        }
        return grip;
    }
    return {};
}

struct Survey
{
    Bands Families{},Refuges{},Climbers{};
    int Probes=0;
};

inline constexpr int Sectors=8,Depth=32;
inline constexpr int ProbeBudget=48, ProbeLimit=3*3*ProbeBudget;
inline constexpr double Turn=6.283185307179586;

// Both signed dense woodland versions participate. A frozen canopy has
// stable parent order even if the render batches were rebuilt or shuffled.
// Keep a bounded sample per sector. No per-tick scans, vegetation synthesis,
// pawn locations or visibility-dependent population changes.
template<class Admit>
Survey Visit(int version,int recipe,const Woods::World& world,const Woods::Canopy& stand,Admit admit)
{
    Survey result;
    if ((version!=1 && version!=2) || !Journeys::ForestMark(version+1,version,recipe,std::int32_t(world.Field.Seed),world.Digest) ||
        !Journeys::MatchesProducer(world.Field,recipe,world.Producer,world.Digest) ||
        !stand.Current(world)) return result;

    struct Pick {std::uint32_t Score; std::size_t Index;};
    struct Sector {std::array<Pick,Depth> Best; int Used=0;};
    Sector rows[3][Sectors]{};
    const auto salt=Scramble(world.Digest^world.Field.Seed^0x72a5b8d1u);
    for (std::size_t i=0;i<stand.Count();++i)
    {
        const auto tree=stand.Parent(i);
        if (!tree) return {};
        const auto* art=Woods::TreeArt::Find(tree->Form);
        if (!art || art->Intent!=Woods::TreeArt::Collision::ExistingProxy) continue;
        const double x=tree->X,y=tree->Y,d2=x*x+y*y;
        if (d2<56.*56.) continue;
        const int band=d2<140.*140.?0:d2<255.*255.?1:2;
        const int sector=(x<0.?4:0)+(y<0.?2:0)+(std::abs(x)<std::abs(y)?1:0);
        auto& row=rows[band][sector];
        const auto score=Scramble(salt^std::uint32_t(tree->Id));
        int at=row.Used;
        if (at==Depth && score>=row.Best[Depth-1].Score) continue;
        if (at<Depth) ++row.Used;
        while (at && row.Best[at-1].Score>score)
        {
            if (at<Depth) row.Best[at]=row.Best[at-1];
            --at;
        }
        row.Best[at]={score,i};
    }
    for (const auto& range:Balance(world.Digest))
    {
        auto& counts=range.Kind==Deer?result.Families:range.Kind==Rabbit?result.Refuges:result.Climbers;
        for (int band=0;band<3;++band)
        {
            int left=ProbeBudget;
            const auto start=Scramble(salt^std::uint32_t(range.Kind+band*Count));
            for (int j=0;left && j<Depth*Sectors && counts[band]<range.Limit[band];++j)
            {
                const auto& row=rows[band][(start+j*5)%Sectors];
                if (!row.Used || j/Sectors>=row.Used) continue;
                const auto& pick=row.Best[(j/Sectors+start/16)%row.Used];
                const auto tree=stand.Parent(pick.Index);
                if (!tree) continue;
                // A species belongs to its accepted parent, never its
                // position in the sample, a mesh index or an arrival order.
                const auto key=Site(salt,recipe,range.Kind,int(tree->Id&65535),int((tree->Id>>16)&65535));
                const int attempts=range.Kind==Squirrel?1:4;
                for (int side=0;left && side<attempts;++side)
                {
                    const double a=Turn*Unit(key)+side*2.39996323,u=Unit(key^0xafe521b9u);
                    const double offset=range.Kind==Rabbit?4.1+.75*u:range.Kind==Deer?6.5+4.7*u:0.;
                    const double heading=a+(range.Kind==Rabbit?.5:range.Kind==Deer?.25:0.)*Turn;
                    const Choice next{*tree,key,tree->X+offset*std::cos(a),tree->Y+offset*std::sin(a),heading};
                    // Shelter has to be real at the end of a rabbit's run.
                    // Families browse light gaps, not the centre of a dense crown.
                    if (range.Kind!=Squirrel)
                    {
                        const auto soil=world.At(next.X,next.Y);
                        if (!soil || soil->SlopeRad>.245 || soil->ElevationM<3.2) continue;
                        const auto floor=stand.At(world,next.X,next.Y);
                        if (!floor || floor->Shade>.50) continue;
                        if (range.Kind==Deer)
                        {
                            // Cull steep glades before any native collision checks.
                            bool level=true;
                            for (const auto& foot:Herd::AtGlade({next.X,next.Y},heading))
                            {
                                const auto site=world.At(foot.X,foot.Y);
                                if (!site || site->SlopeRad>.26) {level=false;break;}
                            }
                            if (!level) continue;
                        }
                        else
                        {
                            const auto cover=stand.At(world,next.X+RefugeM*std::cos(heading),
                                next.Y+RefugeM*std::sin(heading));
                            if (!cover || cover->Shade<.23 || cover->Shade<floor->Shade+.08) continue;
                        }
                    }
                    --left;
                    ++result.Probes;
                    if (admit(range,next)) {++counts[band];break;}
                }
            }
        }
    }
    return result;
}
}
