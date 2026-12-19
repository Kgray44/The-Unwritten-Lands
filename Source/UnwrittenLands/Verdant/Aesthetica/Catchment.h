#pragma once

#include <cmath>

namespace Verdant::Aesthetica
{
// Optional Wildwood material only. Give this a separate empty UV0 scratch
// array, never the original UVs. The caller selects both array and material
// together. Sample the same canonical face and grade as Wildwood::Grow at
// final signed XY, including duplicate seam vertices and inserted bed points.
// These are habitat potentials, independent of instance visibility or counts.
template<class World, class Positions, class UVArray, class HabitatFn>
bool FillCatchment(const World& W, const Positions& Ground, UVArray& Cover, HabitatFn Habitat)
{
    if (!W.Valid() || Ground.Num()<=0 || Cover.Num()!=0) return false;
    Cover.Reserve(Ground.Num());
    for (const auto& P : Ground)
    {
        const double X=.01*P.X, Y=.01*P.Y;
        const auto S=W.At(X,Y);
        if (!S || !std::isfinite(S->ElevationM) || !std::isfinite(S->SlopeRad) ||
            !(S->Moisture>=0. && S->Moisture<=1.))
        {
            Cover.Reset();
            return false;
        }
        const auto H=Habitat(W.Field,X,Y,S->ElevationM,std::tan(S->SlopeRad),S->Moisture);
        if (!(H.Woods>=0. && H.Woods<=1. && H.Meadow>=0. && H.Meadow<=1.))
        {
            Cover.Reset();
            return false;
        }
        Cover.Emplace(H.Woods,H.Meadow);
    }
    return true;
}
}
