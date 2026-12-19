#pragma once
#include "Succession.h"
#include "Verdant/Terra/ValleyTiles.h"

namespace Verdant::Biosphere::Regional
{
// Normalize presentation spacing out of plant ownership. The caller
// supplies a fresh submission serial for each existing Lens ticket.
inline constexpr int AcrossPatch=Terra::Valley::Span/TileM;
static_assert(AcrossPatch==4 && Terra::Valley::Span==48);
inline std::optional<Ticket> PatchTile(Ticket request,const Terra::Valley::PatchKey& section,int slot)
{
    constexpr int limit=Terra::Valley::Limit;
    if (slot<0 || slot>=AcrossPatch*AcrossPatch || section.X< -limit || section.X>=limit ||
        section.Y< -limit || section.Y>=limit || section.Seed!=request.Tile.Field.Seed ||
        section.Version!=request.Tile.Recipe || section.Digest!=request.Terrain ||
        section.Producer!=request.TerrainRevision || (section.SpacingM!=1 && section.SpacingM!=4)) return {};
    request.Tile.X=section.X*AcrossPatch+slot%AcrossPatch;
    request.Tile.Y=section.Y*AcrossPatch+slot/AcrossPatch;
    if (!request.Valid()) return {};
    return request;
}

// Island::SampleGround currently covers [-480,480) on each axis. Do
// not invent dry ground on the outer skirt. A clipped patch can contain
// both supported tiles and unavailable ones.
inline bool InsideContactWindow(const Ticket& t)
{
    const auto covered=[](int i){
        return i*TileM-RequiredHalo>=-480 && (i+1)*TileM+RequiredHalo<480;
    };
    return t.Valid() && covered(t.Tile.X) && covered(t.Tile.Y);
}
}
