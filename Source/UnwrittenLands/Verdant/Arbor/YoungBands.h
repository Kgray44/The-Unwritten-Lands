#pragma once
#include "CrownBands.h"

namespace Verdant::Arbor::YoungBands
{
// Explicit opt-in for the two existing small trees. The main band
// selector and prior full disc reservations remain unchanged. Use only
// on admitted ordinary Whip and Switch, never an unknown replacement.
using Band=CrownBands::Band;
using Profile=CrownBands::Profile;
inline constexpr Band Whip[]={
    {-.061,0.,.526},{0.,.50,.579},{.50,1.,.968},{1.,1.50,1.337},
    {1.50,2.,1.367},{2.,2.193,1.248}
};
inline constexpr Band Switch[]={
    {-.085,0.,.530},{0.,.50,.537},{.50,1.,.988},{1.,1.50,1.171},
    {1.50,2.,1.171},{2.,2.50,1.161},{2.50,2.801,1.010}
};
inline constexpr Profile Forms[]={
    {201,"SM_SugarMaple_Whip",Stand::Find(201)->RootM,1.367,Whip,0,false},
    {301,"SM_PaperBirch_Switch",Stand::Find(301)->RootM,1.171,Switch,0,false}
};
constexpr const Profile* Find(std::uint32_t Code)
{
    for (const auto& P:Forms)
        if (P.Code==Code) return &P;
    return nullptr;
}
}
