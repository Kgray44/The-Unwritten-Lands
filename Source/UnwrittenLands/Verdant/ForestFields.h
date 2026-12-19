#pragma once
#include "Aesthetica/Watershed.h"
#include "Wildwood.h"
#include "Terra/Valley.h"

namespace Verdant::ForestFields
{
// Output pointers refer to disjoint slices of three private, pre-sized arrays.
// Discard the whole batch on any failure, including a missing boundary site.
template<class Position,class Pair>
bool Paint(const Terra::Valley::World& World,const Position* Points,int Count,
           Pair* Geology,Pair* Deposit,Pair* Habitat)
{
    if (Count<=0 || !Points || !Geology || !Deposit || !Habitat) return false;
    for (int I=0; I<Count; ++I)
    {
        const double X=Points[I].X*.01,Y=Points[I].Y*.01;
        const auto S=World.PaintAt(X,Y);
        if (!S || !std::isfinite(S->ElevationM) || !std::isfinite(S->SlopeRad) ||
            !(S->Ground.Moisture>=0. && S->Ground.Moisture<=1.)) return false;
        const auto M=Aesthetica::Watershed(S->Ground);
        if (M.Hardness==0.f && M.Bedrock==0.f && M.Moisture==0.f && M.Deposit==0.f) return false;
        const auto H=Wildwood::Habitat(World.Field,X,Y,S->ElevationM,std::tan(S->SlopeRad),S->Ground.Moisture);
        if (!(H.Woods>=0. && H.Woods<=1. && H.Meadow>=0. && H.Meadow<=1.)) return false;
        Geology[I]=Pair(M.Hardness,M.Bedrock);
        Deposit[I]=Pair(M.Moisture,M.Deposit);
        Habitat[I]=Pair(H.Woods,H.Meadow);
    }
    return true;
}
}
