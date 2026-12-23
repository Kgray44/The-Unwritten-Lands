#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

namespace Quartermaster
{
// Illustrative game drying law from guide 118. The world/weather and existing
// machine power owner provides a verified interval and a nonduplicate work allotment.
// It must commit energy debit, moisture and authoritative load together.
struct MoistureInterval
{
    std::uint64_t World=0,Item=0,Revision=0,Start=0,End=0; // authoritative world seconds
    std::int64_t PassivePpm=0,PassiveTau=0,KilnPpm=0,KilnTau=0;
    std::int64_t KilnWatts=0,EnergyBudgetJ=0;
    bool ControlSafe=false;
    bool operator==(const MoistureInterval&) const = default;
};
struct MoistureState
{
    std::uint64_t World=0,Item=0,Revision=0,Time=0;
    std::int64_t DryGrams=0,Ppm=0;
    MoistureInterval Last{};
    std::int64_t LastEnergyJ=0,LastStartPpm=0;
    bool operator==(const MoistureState&) const = default;
};
constexpr std::int64_t MaxMoisturePpm=2000000;
inline bool MoisturePpmValid(std::int64_t V){return V>=0&&V<=MaxMoisturePpm;}
inline bool ValidMoistureInterval(const MoistureInterval& I)
{
    constexpr std::uint64_t MaxSeconds=7*24*3600;
    constexpr std::int64_t MaxTau=366*24*3600;
    return I.World&&I.Item&&I.End>I.Start&&I.End-I.Start<=MaxSeconds&&
        MoisturePpmValid(I.PassivePpm)&&MoisturePpmValid(I.KilnPpm)&&
        I.PassiveTau>0&&I.PassiveTau<=MaxTau&&I.KilnTau>0&&I.KilnTau<=I.PassiveTau&&
        I.KilnPpm<=I.PassivePpm&&I.KilnWatts>=0&&I.KilnWatts<=1000000&&
        I.EnergyBudgetJ>=0&&I.EnergyBudgetJ<=1000000000000LL;
}
struct MoistureCalculation { std::int64_t Ppm=0,Energy=0; };
inline MoistureCalculation CalculateMoisture(std::int64_t Initial,const MoistureInterval& I)
{
    const auto Seconds=static_cast<std::int64_t>(I.End-I.Start);
    const auto Active=I.ControlSafe&&I.KilnWatts>0 ?
        std::min(Seconds,I.EnergyBudgetJ/I.KilnWatts) : 0;
    const auto Approach=[](double From,std::int64_t To,std::int64_t Dt,std::int64_t Tau) {
        return static_cast<double>(To)+(From-static_cast<double>(To))*std::exp(-static_cast<double>(Dt)/static_cast<double>(Tau));
    };
    const auto First=Approach(static_cast<double>(Initial),I.KilnPpm,Active,I.KilnTau);
    const auto Last=Approach(First,I.PassivePpm,Seconds-Active,I.PassiveTau);
    return {std::clamp<std::int64_t>(std::llround(Last),0,MaxMoisturePpm),Active*I.KilnWatts};
}
inline bool ValidMoisture(const MoistureState& S)
{
    if(!S.World||!S.Item||S.DryGrams<=0||S.DryGrams>1000000000||!MoisturePpmValid(S.Ppm))return false;
    if(!S.Revision)return S.Last==MoistureInterval{}&&!S.LastEnergyJ&&!S.LastStartPpm;
    const auto& I=S.Last;
    if(!ValidMoistureInterval(I)||I.World!=S.World||I.Item!=S.Item||I.Revision!=S.Revision-1||
        I.End!=S.Time||!MoisturePpmValid(S.LastStartPpm))return false;
    const auto C=CalculateMoisture(S.LastStartPpm,I);
    return C.Ppm==S.Ppm&&C.Energy==S.LastEnergyJ;
}
inline std::int64_t WetMass(const MoistureState& S)
{
    if(!ValidMoisture(S))return 0;
    return S.DryGrams+(S.DryGrams*S.Ppm+500000)/1000000;
}
enum class MoistureResult : std::uint8_t { Applied,Replay,Denied,Stale,Conflict,Invalid };
struct MoisturePlan { MoistureResult Status=MoistureResult::Invalid; MoistureState State{}; };
inline MoisturePlan AdvanceMoisture(const MoistureState& S,const MoistureInterval& I,bool Authorized)
{
    const auto Refuse=[&](MoistureResult R){return MoisturePlan{R,S};};
    if(!Authorized||I.World!=S.World||I.Item!=S.Item)return Refuse(MoistureResult::Denied);
    if(!ValidMoisture(S)||!ValidMoistureInterval(I))return Refuse(MoistureResult::Invalid);
    if(S.Revision && I.Revision==S.Revision-1 && I.Start==S.Last.Start)
        return Refuse(I==S.Last?MoistureResult::Replay:MoistureResult::Conflict);
    if(I.Revision!=S.Revision||I.Start!=S.Time)return Refuse(MoistureResult::Stale);
    if(S.Revision==std::numeric_limits<std::uint64_t>::max())return Refuse(MoistureResult::Invalid);
    const auto C=CalculateMoisture(S.Ppm,I);
    auto N=S;N.Ppm=C.Ppm;N.LastStartPpm=S.Ppm;N.LastEnergyJ=C.Energy;N.Last=I;N.Time=I.End;++N.Revision;
    return {MoistureResult::Applied,N};
}
}
