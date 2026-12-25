#pragma once
#include "HanamiFloralHabitat.h"
#include <cstdint>

namespace Unwritten::Hanami
{
// A read-only observation of the existing world time/rule owner. Hanami
// neither advances this value nor interpolates an offline calendar itself.
enum class BloomMode : unsigned char { FixedSpringStudy, EternalBloom, ExtendedBloom, NaturalSeasons };
enum class BloomPhase : unsigned char { Bud, Opening, Ripe, Spent, Leaf, Dormant };
struct OwnerBloomObservation
{
    std::uint64_t World=0,Recipe=0,Update=0;
    std::uint32_t Season=0;
    BloomMode Mode=BloomMode::FixedSpringStudy;
    BloomPhase Phase=BloomPhase::Bud;
    double Ripe=0.,Wetness=0.;
    bool SharedOwnerAccepted=false,PhysicalCohortPresent=false;
};
inline bool Valid(const OwnerBloomObservation& o)
{
    return o.World&&o.Recipe&&o.Update&&o.Season&&o.SharedOwnerAccepted&&
        unsigned(o.Mode)<=unsigned(BloomMode::NaturalSeasons)&&unsigned(o.Phase)<=unsigned(BloomPhase::Dormant)&&
        std::isfinite(o.Ripe)&&o.Ripe>=0.&&o.Ripe<=1.&&std::isfinite(o.Wetness)&&o.Wetness>=0.&&o.Wetness<=1.;
}
// The initial playable study is explicitly fixed spring, never a simulated
// yearly cycle. Presentation changes cannot create or replenish cohort stock.
inline bool CanShed(const OwnerBloomObservation& o)
{
    return Valid(o)&&o.PhysicalCohortPresent&&o.Phase==BloomPhase::Ripe&&o.Ripe>=.65&&o.Wetness<=.85;
}
inline bool CanAdmitNextSeason(const OwnerBloomObservation& last,const OwnerBloomObservation& next,
    bool ExistingWorldOwnerConfirmedNewPhysicalCohort)
{
    return Valid(last)&&Valid(next)&&last.World==next.World&&last.Recipe==next.Recipe&&
        last.Mode!=BloomMode::FixedSpringStudy&&next.Mode!=BloomMode::FixedSpringStudy&&
        next.Update>last.Update&&next.Season>last.Season&&ExistingWorldOwnerConfirmedNewPhysicalCohort&&next.PhysicalCohortPresent;
}
// Pure advisory whole-batch contact eligibility. The current terrain, water,
// movement and Zephyr owners provide the actual contact and local air. This
// helper cannot generate inventory, invoke effects, or issue a physical update.
enum class DepositDisturbanceKind : unsigned char { SharedAir, Foot, Water };
struct DepositContactObservation
{
    std::uint64_t World=0,Recipe=0,Sequence=0,Event=0;
    std::uint32_t TerrainRevision=0,WaterRevision=0;
    DepositDisturbanceKind Cause=DepositDisturbanceKind::SharedAir;
    double Wetness=0.,LocalAirMps=0.;
    bool ValidActualGroundContact=false,ActualMovementOrFlow=false,ActualZephyrAccepted=false,ActualWaterContact=false;
};
enum class DepositDisposition : unsigned char { Hold, Lift, Afloat };
inline DepositDisposition Disturbance(const DepositContactObservation& q,
    std::uint64_t world,std::uint64_t recipe,std::uint32_t terrainRevision,std::uint32_t waterRevision)
{
    if(!world||!recipe||!terrainRevision||!waterRevision||q.World!=world||q.Recipe!=recipe||
       q.TerrainRevision!=terrainRevision||q.WaterRevision!=waterRevision||!q.Sequence||!q.Event||
       !q.ValidActualGroundContact||!q.ActualMovementOrFlow||!q.ActualZephyrAccepted||
       !std::isfinite(q.Wetness)||q.Wetness<0.||q.Wetness>1.||!std::isfinite(q.LocalAirMps)||q.LocalAirMps<0.)return DepositDisposition::Hold;
    // Water contact is separately physically admitted, including soaked petals.
    if(q.Cause==DepositDisturbanceKind::Water)return q.ActualWaterContact?DepositDisposition::Afloat:DepositDisposition::Hold;
    if(q.ActualWaterContact||q.Wetness>.45)return DepositDisposition::Hold;
    if(q.Cause==DepositDisturbanceKind::Foot)return DepositDisposition::Lift;
    if(q.Cause==DepositDisturbanceKind::SharedAir&&q.LocalAirMps>=1.5)return DepositDisposition::Lift;
    return DepositDisposition::Hold;
}
}
