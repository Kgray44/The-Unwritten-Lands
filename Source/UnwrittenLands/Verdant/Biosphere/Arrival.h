#pragma once
#include "PilotProof.h"
#include "../Arbor/DisplayInputs.h"
#include <numbers>

namespace Verdant::Biosphere::Regional
{
// Island-local metres, upright. Z is the proposed capsule centre after
// tracing the destination floor. HalfHeight includes both rounded ends.
struct ArrivalCapsule
{
    double X,Y,Z,Radius,HalfHeight;
};

struct ArrivalStamp
{
    std::uint32_t Producer,Terrain;
    Key Ids,Trunks,Full;
};

// ForestC, unmodified 1166 cove with the fitted boulder policy.
// This is a comparison receipt only. It cannot authorize a batch.
inline constexpr ArrivalStamp CoveStamp{EastCove,0x13780f7cu,
    0x2a6aa01eb9609e6aull,0x0f41108fc0a7ac08ull,0xb3740891b6d0247aull};

enum class ArrivalState { Unavailable, Blocked, Clear };
struct ArrivalCheck
{
    ArrivalState State=ArrivalState::Unavailable;
    Key Nearest=0;
    double GapM=0.;
    int Tested=0;
};

namespace ArrivalDetail
{
// Local SM_FirNanite capsule centre from Arbor Stand.h. Every authorized
// tree has uniform scale, vertical axis and yaw measured in degrees.
// Height is the full capsule height, not the cylinder length.
inline ArrivalCapsule Body(const Tree& p)
{
    const double angle=p.Yaw*(std::numbers::pi/180.);
    const double c=std::cos(angle),s=std::sin(angle);
    return {p.X+p.Scale*(.04*c+.02*s),p.Y+p.Scale*(.04*s-.02*c),
            p.Z+1.99*p.Scale,p.Radius,p.Height*.5};
}

inline bool Valid(const ArrivalCapsule& p)
{
    return std::isfinite(p.X) && std::isfinite(p.Y) && std::isfinite(p.Z) &&
        std::isfinite(p.HalfHeight) && p.Radius>0. && p.Radius<=p.HalfHeight;
}

// Distance between the two vertical line segments minus their radii.
// Snap only numerical roundoff at tangency to contact. No gameplay pad.
inline double Gap(const ArrivalCapsule& a,const ArrivalCapsule& b)
{
    const double z=std::max(0.,std::abs(a.Z-b.Z)-(a.HalfHeight-a.Radius)-(b.HalfHeight-b.Radius));
    const double gap=std::hypot(a.X-b.X,a.Y-b.Y,z)-(a.Radius+b.Radius);
    const double scale=std::max({1.,std::abs(a.X),std::abs(a.Y),std::abs(a.Z),
        std::abs(b.X),std::abs(b.Y),std::abs(b.Z),a.HalfHeight,b.HalfHeight});
    return std::abs(gap)<=16.*std::numeric_limits<double>::epsilon()*scale ? 0. : gap;
}
}

// Borrow only the result of this stand's FPilot::Resolve. The caller
// independently supplies the current destination ticket and the expected
// receipt. Check all proxies, including those reaching across the outer
// edge of a tile. Clear refers only to the deferred pilot trunks. Core
// still owns the dry floor, stock collision, destination and teleport.
[[nodiscard]] inline ArrivalCheck CheckArrival(const PilotBatch* resolved,const Ticket& current,
                                              ArrivalCapsule pawn,ArrivalStamp expected)
{
    if (!resolved || !current.Valid() || current!=resolved->Input ||
        current.Tile.X || current.Tile.Y || current.Tile.Field.Seed!=1166u ||
        current.Forms!=Palette::Expanded || current.Edits!=1 || current.Epoch!=1 || current.Serial!=1 ||
        current.Terrain!=expected.Terrain || current.TerrainRevision!=expected.Producer ||
        !ArrivalDetail::Valid(pawn) || std::abs(pawn.X)>current.Tile.Field.Radius ||
        std::abs(pawn.Y)>current.Tile.Field.Radius) return {};
    const auto trees=resolved->Trees();
    if (!Verdant::Arbor::Pilot::ValidRows(trees,resolved->Groups(),resolved->Physical)) return {};
    for (const auto& mix:resolved->HabitatMix) if (mix.Revision!=1) return {};
    const PilotProof proof(*resolved);
    if (proof.Ids!=expected.Ids || proof.Trunks!=expected.Trunks || proof.Full!=expected.Full) return {};

    ArrivalCheck result;
    for (const auto& tree:trees)
    {
        if (tree.Intent!=Collision::ExistingProxy) continue;
        const auto body=ArrivalDetail::Body(tree);
        if (!ArrivalDetail::Valid(body)) return {};
        const double gap=ArrivalDetail::Gap(pawn,body);
        if (!std::isfinite(gap)) return {};
        if (!result.Tested || gap<result.GapM || (gap==result.GapM && tree.Id<result.Nearest))
        {
            result.GapM=gap;
            result.Nearest=tree.Id;
        }
        ++result.Tested;
    }
    if (!result.Tested || result.Tested!=resolved->Physical) return {};
    result.State=result.GapM>0. ? ArrivalState::Clear : ArrivalState::Blocked;
    return result;
}
}
