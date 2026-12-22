#pragma once
#include <algorithm>
#include <cstdint>
#include <limits>
namespace Artisan
{
struct GrowthInterval{
    std::uint64_t World=0,Member=0,Generation=0,Revision=0,Start=0,End=0;
    std::int64_t RateCm3PerSecond=0,VolumeLimitCm3=0,SiteFreeCm3=0;
    bool operator==(const GrowthInterval&)const=default;
};
struct Plot
{
    std::uint64_t World=0,Member=0,Generation=0,Revision=0,Epoch=0;
    std::int64_t VolumeCm3=0,LastAddedCm3=0;
    std::uint64_t LastEnd=0;
    GrowthInterval Last{};
};
struct GrowthAccess {bool Authorized=false,IntervalConfirmed=false,CompatibleGuide=false,Clearance=false,HabitatClear=false;};
enum class GrowthStatus : std::uint8_t {Applied,Replay,Conflict,Blocked,Stale,Invalid};
struct GrowthProposal {GrowthStatus Status=GrowthStatus::Invalid;Plot State{};};
inline GrowthProposal Grow(const Plot& P,const GrowthInterval& I,GrowthAccess A)
{
    const auto Refuse=[&](GrowthStatus S){return GrowthProposal{S,P};};
    if(!P.World||!P.Member||!P.Generation||!P.Revision||P.Revision==std::numeric_limits<std::uint64_t>::max()||
        P.VolumeCm3<0||P.VolumeCm3>1000000000||P.LastEnd!=P.Last.End||I.End<=I.Start||I.End-I.Start>30*24*3600||
        I.RateCm3PerSecond<0||I.RateCm3PerSecond>1000||I.VolumeLimitCm3<0||I.VolumeLimitCm3>100000000||
        I.SiteFreeCm3<0||I.SiteFreeCm3>100000000)return Refuse(GrowthStatus::Invalid);
    if(!A.Authorized||!A.IntervalConfirmed||!A.CompatibleGuide||!A.Clearance||!A.HabitatClear)return Refuse(GrowthStatus::Blocked);
    if(I.World!=P.World||I.Member!=P.Member||I.Generation!=P.Generation)return Refuse(GrowthStatus::Stale);
    if(P.LastEnd&&I.Start==P.Last.Start)return Refuse(I==P.Last?GrowthStatus::Replay:GrowthStatus::Conflict);
    if(I.Start!=P.Epoch||I.Revision!=P.Revision)return Refuse(GrowthStatus::Stale);
    const auto Added=std::min({I.RateCm3PerSecond*static_cast<std::int64_t>(I.End-I.Start),I.VolumeLimitCm3,
        I.SiteFreeCm3,std::int64_t(1000000000)-P.VolumeCm3});
    auto N=P;N.VolumeCm3+=Added;N.LastAddedCm3=Added;N.Epoch=I.End;N.LastEnd=I.End;N.Last=I;++N.Revision;
    return {GrowthStatus::Applied,N}; // no stock minted until Verdant commits a harvest delta
}
struct EventDelta
{
    std::uint64_t World=0,Member=0,Generation=0,Revision=0,Event=0; // monotonically ordered authoritative event receipt
    std::int64_t ExposedCm3=0;
    bool operator==(const EventDelta&)const=default;
};
struct NaturalSource
{
    std::uint64_t World=0,Member=0,Generation=0,Revision=0;
    std::int64_t FiniteCm3=0,ExposedCm3=0;
    std::uint64_t LastEvent=0;
    EventDelta Last{};
};
struct ExposureProposal {GrowthStatus Status=GrowthStatus::Invalid;NaturalSource State{};};
inline ExposureProposal Expose(const NaturalSource& S,const EventDelta& E,bool HostConfirmed,bool HabitatClear)
{
    const auto Refuse=[&](GrowthStatus R){return ExposureProposal{R,S};};
    if(!HostConfirmed||!HabitatClear)return Refuse(GrowthStatus::Blocked);
    if(!S.World||!S.Member||!S.Generation||!S.Revision||S.FiniteCm3<=0||S.ExposedCm3<0||
       S.ExposedCm3>S.FiniteCm3||S.LastEvent!=S.Last.Event||!E.Event||E.ExposedCm3<=0||
       S.Revision==std::numeric_limits<std::uint64_t>::max())return Refuse(GrowthStatus::Invalid);
    if(E.World!=S.World||E.Member!=S.Member||E.Generation!=S.Generation)return Refuse(GrowthStatus::Stale);
    if(E.Event==S.LastEvent)return Refuse(E==S.Last?GrowthStatus::Replay:GrowthStatus::Conflict);
    if(E.Event<S.LastEvent||E.Revision!=S.Revision)return Refuse(GrowthStatus::Stale);
    if(E.ExposedCm3>S.FiniteCm3-S.ExposedCm3)return Refuse(GrowthStatus::Invalid);
    auto N=S;N.ExposedCm3+=E.ExposedCm3;N.LastEvent=E.Event;N.Last=E;++N.Revision;
    return {GrowthStatus::Applied,N};
}
enum class LivingSupport : std::uint8_t {Growing,Touching,Connected,Approved};
struct SupportFacts{bool Touch=false,Continuous=false,HostRated=false,IndependentPassage=false;};
inline LivingSupport StructuralUse(SupportFacts F){
    if(!F.Touch)return LivingSupport::Growing;
    if(!F.Continuous)return LivingSupport::Touching;
    return F.HostRated&&F.IndependentPassage?LivingSupport::Approved:LivingSupport::Connected;
}
}
