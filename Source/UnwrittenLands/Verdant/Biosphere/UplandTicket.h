#pragma once
#include "Regional.h"
#include "../Terra/ValleyTiles.h"

namespace Verdant::Biosphere::Regional
{
inline constexpr Terra::Valley::PatchKey UplandPatch{205,0x1d843395u,UplandProducer,8,-1,-1,4};
inline bool Upland205(const Ticket& t)
{
    return t.Valid() && t.Tile.Field.Seed==UplandPatch.Seed && t.Terrain==UplandPatch.Digest &&
        t.TerrainRevision==UplandProducer && t.Rules==ConnectedRevision && t.Forms==Palette::Expanded &&
        t.Edits==1 && t.Epoch==1 && t.Serial==1 && !t.Tile.X && !t.Tile.Y;
}
inline bool UplandPoint(double x,double y)
{
    return x>=-48. && x<0. && y>=-48. && y<0.;
}
}
