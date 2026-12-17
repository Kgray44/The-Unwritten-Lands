"""Generate a review-only Core diff. No source modifications, UObjects or UE launch."""
import argparse
import difflib
from pathlib import Path
import sys


def once(text, old, replacement):
    if text.count(old) != 1:
        raise ValueError("Unexpected 034 meadow source, inspect drift first")
    return text.replace(old, replacement)


def declaration(text):
    return once(text, "    FVector LastMeadowEye=FVector::ZeroVector;\n    FVector LastMeadowLook=FVector::ZeroVector;",
                "    FVector LastMeadowEye=FVector::ZeroVector, LastMeadowLook=FVector::ZeroVector;\n"
                "    int32 MeadowWorkTick=0;")


def implementation(text):
    text = once(text, '#include "Horizon.h"', '''#include "Horizon.h"
#include "Performance/Meadow/TileBudget.h"''')
    text = once(text, """    if (MeadowSettled && FVector::DistSquared(Eye,LastMeadowEye)<10000. &&
        FVector::DistSquared(Look,LastMeadowLook)<.008) return;
    const double Start=FPlatformTime::Seconds();""", """    const bool Unchanged=MeadowSettled && FVector::DistSquared(Eye,LastMeadowEye)<10000. &&
        FVector::DistSquared(Look,LastMeadowLook)<.008;
#if !UE_BUILD_SHIPPING
    static const bool PaceFlag=FParse::Param(FCommandLine::Get(),TEXT("MeadowPace"));
    static const bool WorkFlag=FParse::Param(FCommandLine::Get(),TEXT("MeadowWork"));
    const bool Pace=PaceFlag && !PreviewOnly && GetNetMode()==NM_Standalone;
    const bool TraceWork=WorkFlag && !PreviewOnly && GetNetMode()==NM_Standalone;
#else
    constexpr bool Pace=false, TraceWork=false;
#endif
    if (Unchanged && !TraceWork) return;
    const double Start=FPlatformTime::Seconds();
    auto Elapsed=[&](){return (FPlatformTime::Seconds()-Start)*1.e6;};
    Unwritten::Meadow::FWork Work;
    auto Report=[&](int32 Waiting,int32 Leaving)
    {
        if (!TraceWork || MeadowWorkTick>1200) return;
        if (++MeadowWorkTick>1200)
        {
            UE_LOG(LogTemp,Display,TEXT("GENESIS_MEADOW_WORK_LIMIT"));
            return;
        }
        const double Total=Elapsed();
        const double Scan=FMath::Max(0.,Total-Work.AddUs-Work.RetireUs);
        UE_LOG(LogTemp,Display,TEXT("GENESIS_MEADOW_WORK tick=%d budgeted=%d added=%d retired=%d queued_add=%d queued_retire=%d tiles=%d scan_us=%.3f retire_us=%.3f add_us=%.3f max_add_us=%.3f max_retire_us=%.3f total_us=%.3f"),
            MeadowWorkTick,int32(Pace),Work.Added,Work.Retired,Waiting,Leaving,MeadowTiles.Num(),
            Scan,Work.RetireUs,Work.AddUs,Work.MaxAddUs,Work.MaxRetireUs,Total);
    };
    if (Unchanged) { Report(0,0); return; }
    TArray<FIntPoint,TInlineAllocator<Unwritten::Meadow::MaxResident>> Outgoing;""")
    text = once(text, """        if (auto* Old=It.Value().Get())""", """        // The incoming disk/cone is strictly inside the retention envelope,
        // so a deferred key cannot hide a pending addition for this view.
        if (Pace) { Outgoing.Add(It.Key()); continue; }
        const double Before=TraceWork ? Elapsed() : 0.;
        if (auto* Old=It.Value().Get())""")
    text = once(text, "        It.RemoveCurrent();",
                "        It.RemoveCurrent();\n        if (TraceWork) Work.RetiredIn(Elapsed()-Before);")
    return once(text, """    int32 Added=0;
    for (const auto& Item : Pending)
    {
        AddMeadowTile(Grid,Item.Key);
        ++Added;
        if (!PreviewOnly && (Added>=4 || FPlatformTime::Seconds()-Start>.0015)) break;
    }
    MeadowSettled=Added==Pending.Num();""", """    if (Pace)
    {
        // Keys only. Never keep a map iterator through AddMeadowTile.
        Work=Unwritten::Meadow::Advance(MeadowTiles.Num(),Pending.Num(),Outgoing.Num(),Elapsed,
            [&](int32 I){AddMeadowTile(Grid,Pending[I].Key);},
            [&](int32 I)
            {
                const auto Key=Outgoing[I];
                if (auto* Old=MeadowTiles.FindChecked(Key).Get())
                {
                    Generated.RemoveSingleSwap(Old);
                    Old->DestroyComponent();
                }
                MeadowTiles.Remove(Key);
            });
    }
    else
    {
        for (const auto& Item : Pending)
        {
            const double Before=TraceWork ? Elapsed() : 0.;
            AddMeadowTile(Grid,Item.Key);
            if (TraceWork) Work.AddedIn(Elapsed()-Before);
            else ++Work.Added;
            if (!PreviewOnly && (Work.Added>=4 || FPlatformTime::Seconds()-Start>.0015)) break;
        }
    }
    const int32 Waiting=Pending.Num()-Work.Added;
    const int32 Leaving=Pace ? Outgoing.Num()-Work.Retired : 0;
    MeadowSettled=Waiting==0 && Leaving==0;
    Report(Waiting,Leaving);""")


def generate(root, probe=None):
    result = []
    for name, edit in (("Horizon.h", declaration), ("Meadow.cpp", implementation)):
        relative = "Source/UnwrittenLands/" + name
        old = (root / relative).read_text(encoding="utf-8")
        new = edit(old)
        if probe == name:
            return new
        result.extend(difflib.unified_diff(old.splitlines(True), new.splitlines(True),
                                           "a/" + relative, "b/" + relative))
    return "".join(result)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--probe", choices=["Horizon.h", "Meadow.cpp"])
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[3])
    args = parser.parse_args()
    sys.stdout.buffer.write(generate(args.root, args.probe).encode("utf-8"))
