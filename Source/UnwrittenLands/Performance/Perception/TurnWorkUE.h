#pragma once

#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "TurnWork.h"
#include "TurnProof.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Templates/UnrealTemplate.h"

namespace Unwritten::Perception
{
// Keep the editor trial in sync with the two array strides in TurnWork.decode.
static_assert(sizeof(FTransform)==96);
static_assert(sizeof(FInstancedStaticMeshInstanceData)==128);

// Included only by the standalone trial's Meadow.cpp. The dynamic scope
// never crosses the game thread or owns a component. An inner update restores
// the caller's pointer. Multiple producers invalidate the offline receipt.
class FTurnScope final
{
    inline static thread_local FTurnWork* Current=nullptr;
    // Emit is templated. Idle and scanning callbacks must share one sequence.
    inline static uint32 Serial=0;
    TOptional<FTurnWork> Record;
    TGuardValue<FTurnWork*> Restore;

    static bool Proving()
    {
        static const bool On=FParse::Param(FCommandLine::Get(),TEXT("TurnProof"));
        return On;
    }

    static FTurnProof& Journal()
    {
        // The standalone editor process admits one world and one walk.
        static const auto Proof=MakeUnique<FTurnProof>();
        return *Proof;
    }

public:
    static bool Enabled()
    {
        static const bool Active=[]()
        {
            const TCHAR* Args=FCommandLine::Get();
            return FParse::Param(Args,TEXT("TurnWork")) && FParse::Param(Args,TEXT("TurnTrack")) &&
                   FParse::Param(Args,TEXT("TurnLens")) && FParse::Param(Args,TEXT("TurnSurvey")) &&
                   FParse::Param(Args,TEXT("MeadowAudit")) && FParse::Param(Args,TEXT("unattended")) &&
                   FParse::Param(Args,TEXT("DiscoveryKeys")) && !FParse::Param(Args,TEXT("TurnLegacy5"));
        }();
        return Active;
    }

    explicit FTurnScope(bool On) : Restore(Current,On ? &Record.Emplace() : nullptr)
    {
        if (On)
        {
            check(IsInGameThread());
            if (Proving()) (void)Journal();
            Current->Begin(GFrameCounter,FPlatformTime::Seconds());
        }
    }
    static FTurnWork* Get() { return Current; }

    static FTurnWork::FPlacement* Placement()
    {
        // Placed() increments Added after PlaceMeadow has returned.
        if (!Current || !Proving() || Current->Added>=Current->Cold.size()) return nullptr;
        return &Current->Cold[Current->Added];
    }

    static void Observe(const TArray<FTransform>& Plants, int32 Seed)
    {
        if (!Current || !Proving()) return;
        if (!Current->Added) { Current->Valid=false; return; }
        auto& A=Current->Additions[Current->Added-1];
        if (A.Proof || A.Count!=uint32(Plants.Num())) { Current->Valid=false; return; }
        A.Proof=unsigned(Journal().Observe(A.Key,A.Count,Seed,[&Plants](unsigned I)
        {
            const auto& Transform=Plants[int32(I)];
            const auto T=Transform.GetTranslation();
            const auto Q=Transform.GetRotation();
            const auto S=Transform.GetScale3D();
            return FPlantValues{T.X,T.Y,T.Z,Q.X,Q.Y,Q.Z,Q.W,S.X,S.Y,S.Z};
        }));
    }

    template<class TPending>
    void Emit(double GameSeconds, int32 Live, const FVector& Eye, const FVector& Look,
              int32 Remaining, TPending KeyAt)
    {
        if (!Record) return;
        auto& Work=Record.GetValue();
        const auto* S=Work.Finish(FPlatformTime::Seconds());
        // A single standalone game world is permitted per leased process.
        ++Serial;
        if (!S || Live<0 || Live>Meadow::MaxResident || Serial>320 || Work.Frame!=GFrameCounter)
        {
            if (Serial<=321) UE_LOG(LogTemp,Error,TEXT("GENESIS_TURN_WORK invalid"));
            return;
        }
        // Logging and formatting occur after the last budget decision.
        FString Added,Removed,Extra;
        if (Proving()) Extra=TEXT(",\"proof\":[");
        for (unsigned I=0; I<Work.Added; ++I)
        {
            const auto& A=Work.Additions[I];
            if (Proving())
            {
                Extra+=FString::Printf(TEXT("%s[%u,%u]"),I ? TEXT(",") : TEXT(""),A.Key,A.Proof);
                const auto& C=Work.Cold[I];
                // A reuse bypasses PlaceMeadow entirely, including these timers.
                if (C.Candidates)
                    UE_LOG(LogTemp,Display,TEXT("GENESIS_PLACEMENT seq=%u key=%u candidates=%u habitat=%u fits=%u seats=%u fit_ns=%llu seat_ns=%llu bed_checks=%u"),
                        Serial,A.Key,C.Candidates,C.Habitat,C.Fits,C.Seats,
                        uint64(C.FitSeconds*1.e9+.5),uint64(C.SeatSeconds*1.e9+.5),C.BedChecks);
            }
            Added+=FString::Printf(TEXT("%s[%u,%u,%u,%llu,%llu,%llu]"),I ? TEXT(",") : TEXT(""),
                A.Key,A.Count,A.Capacity,uint64(A.Bytes),uint64(A.InstanceBytes),uint64(A.PlacementUs*1000.+.5));
        }
        if (Proving()) Extra+=TEXT("]");
        for (unsigned I=0; I<Work.Removed; ++I)
            Removed+=FString::Printf(TEXT("%s%u"),I ? TEXT(",") : TEXT(""),Work.Departures[I]);
        static const bool Demand=FParse::Param(FCommandLine::Get(),TEXT("TurnDemand"));
        if (Demand)
        {
            if (Proving() || Remaining<0 || Remaining>Meadow::MaxResident-Live)
            {
                UE_LOG(LogTemp,Error,TEXT("GENESIS_TURN_WORK invalid waiting count"));
                return;
            }
            // Read the existing sorted suffix only after the stock budget
            // check and stage timer. No queue or actor pointer escapes.
            FString Waiting;
            for (int32 I=0; I<Remaining; ++I)
            {
                const FIntPoint K=KeyAt(I);
                Waiting+=FString::Printf(TEXT("%s%u"),I ? TEXT(",") : TEXT(""),FTurnWork::Key(K.X,K.Y));
            }
            Extra+=FString::Printf(TEXT(",\"demand\":{\"eye\":[%.17g,%.17g],\"look\":[%.17g,%.17g],\"waiting\":[%s],\"issue_us\":%llu}"),
                Eye.X,Eye.Y,Look.X,Look.Y,*Waiting,uint64(FPlatformTime::Seconds()*1.e6+.5));
        }
        const auto Ns=[](double Us){ return uint64(Us*1000.+.5); };
        UE_LOG(LogTemp,Display,TEXT("GENESIS_TURN_WORK {\"seq\":%u,\"frame\":%llu,\"game\":%.7f,\"wall_us\":%llu,\"stride\":%u,\"instance\":%u,\"scan\":%u,\"live\":%d,\"destroyed\":%u,\"update\":%llu,\"retire\":%llu,\"place\":%llu,\"setup\":%llu,\"reg\":%llu,\"submit\":%llu,\"added\":[%s],\"removed\":[%s]%s}"),
            Serial,uint64(Work.Frame),GameSeconds,uint64(Work.Start*1.e6+.5),
            uint32(sizeof(FTransform)),uint32(sizeof(FInstancedStaticMeshInstanceData)),S->Scans,
            Live,S->Destroyed,Ns(S->Update),Ns(S->Retirement),Ns(S->Placement),Ns(S->Setup),
            Ns(S->Registration),Ns(S->Submission),*Added,*Removed,*Extra);
    }
};
}
#endif
