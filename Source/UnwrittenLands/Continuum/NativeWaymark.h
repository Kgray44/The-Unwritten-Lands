#pragma once

#include "../Horizon.h"
#include "../Homestead/Homestead.h"
#include "Kismet/GameplayStatics.h"
#include "Generation.h"

namespace Continuum
{
// Core-only bridge for a staged UWaymark. No slot discovery, live changes,
// authority grants or alternate SaveGame class. Derive ValidateCamp from
// the admitted owners when extending past the first beam.
static_assert(static_cast<int>(EHomeKind::Foundation)==6 && static_cast<int>(EHomeKind::Column)==15 &&
              static_cast<int>(EHomeKind::Beam)==16 && static_cast<int>(EHomeKind::Count)==27);

struct NativeWaymark
{
    static Result Capture(UWaymark& Source,Buffer& Out)
    {
        if (Source.HomeData.Num()>8192) return Result::Full;
        TArray<uint8> Raw;
        if (!UGameplayStatics::SaveGameToMemory(&Source,Raw) || Raw.IsEmpty()) return Result::Damaged;
        if (Raw.Num()>static_cast<int32>(MaxBytes)) return Result::Full;
        Out.assign(Raw.GetData(),Raw.GetData()+Raw.Num());
        return Result::Ready;
    }

    // Game thread only. Caller retains the returned object across async work
    // and runs CheckReelReturn, Visit and all existing admission checks.
    static UWaymark* Decode(Bytes Raw)
    {
        if (Raw.empty() || Raw.size()>MaxBytes) return nullptr;
        TArray<uint8> Data;
        Data.Append(Raw.data(),static_cast<int32>(Raw.size()));
        return Cast<UWaymark>(UGameplayStatics::LoadGameFromMemory(Data));
    }

    Result ReadMark(Bytes Raw,Mark& Out) const
    {
        const auto* Loaded=Decode(Raw);
        if (!Loaded || Loaded->HomeData.Num()>8192 || Loaded->Region.IsNone()) return Result::Damaged;
        Out=Project(*Loaded,TCHAR_TO_UTF8(*Loaded->Region.ToString()));
        return Result::Ready;
    }

    Result ValidateCamp(Bytes Data,const Repair&,std::span<const Piece>) const
    {
        return Data.empty() ? Result::Ready : Result::MissingContent;
    }
};
}
