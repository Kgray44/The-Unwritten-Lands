#pragma once

// UE-independent classification of requested versus effective renderer controls.
namespace Radiance::Tracing
{
constexpr bool HighQuality(int Level) { return Level>=2; }
constexpr bool CompanionGI(bool MasterSelected,int GIQuality,int ReflectionQuality)
{
    return MasterSelected && HighQuality(GIQuality) && HighQuality(ReflectionQuality);
}
constexpr bool EffectiveLumen(bool Master,int Lumen,int Quality,int Method,int Allow)
{
    return Master && Lumen==1 && HighQuality(Quality) && Method==1 && Allow==1;
}
// Coverage and the hardware master transition are independent axes. A
// held-on master or partial Lumen view must not hide an actually active path.
enum class ECoverage { None, GIOnly, ReflectionsOnly, Both };
constexpr ECoverage Coverage(bool GI,bool Reflections)
{
    return GI ? (Reflections ? ECoverage::Both : ECoverage::GIOnly) :
        (Reflections ? ECoverage::ReflectionsOnly : ECoverage::None);
}
constexpr bool AnyLumen(bool GI,bool Reflections) { return GI || Reflections; }
constexpr bool MasterRestartPending(bool Capable,bool SavedMaster,bool ActiveMaster,bool ControlBlocked=false)
{
    return Capable && SavedMaster!=ActiveMaster && !ControlBlocked;
}
enum class EStatus { Unavailable, PendingOn, PendingOff, Off, Both, GIOnly, ReflectionsOnly, LumenInactive, MasterOnly };
constexpr EStatus Status(bool Capable,bool SavedMaster,bool ActiveMaster,bool SavedLumen,bool GI,bool Reflections)
{
    if (!Capable) return EStatus::Unavailable;
    if (MasterRestartPending(Capable,SavedMaster,ActiveMaster)) return SavedMaster ? EStatus::PendingOn : EStatus::PendingOff;
    if (!ActiveMaster) return EStatus::Off;
    if (GI && Reflections) return EStatus::Both;
    if (GI) return EStatus::GIOnly;
    if (Reflections) return EStatus::ReflectionsOnly;
    return SavedLumen ? EStatus::LumenInactive : EStatus::MasterOnly;
}
}
