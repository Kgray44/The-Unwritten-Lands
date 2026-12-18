"""Print the standalone, Development Editor-only fixed-lens experiment.

No asset changes or independent engine invocation. Use on reviewed inputs,
separately from the paired observer, and remove the complete diff to withdraw.
"""
import difflib
from hashlib import sha1
from pathlib import Path
import sys

from Tools.Performance.Meadow.MeadowPatch import once
from .MeadowReplay import FLOW_HORIZON, verify_sources

ROOT = Path(__file__).resolve().parents[3]
BASE = "Source/UnwrittenLands/"
PINS = {
    "Horizon.h": "f0384aeb78063453a8b8045da8aa872775be1b2a",
    "Island.cpp": "2e3b1a90781f9203c2b299f2b28539d2346c9fb1",
    "Meadow.cpp": "46df23f7aa2dd8be979d90793ce39babba798cf8",
    "Spindrift.cpp": "7b5f57f960796f8eefb4210b8187e346e171f5ec",
}
WINDWARD = {"Horizon.h": "4a60acf77aae19290319fc0a4e6e9aae871701c0",
            "Spindrift.cpp": "552dfc20bd3f56228fc97ae1027a69639e45fec2"}
IF = "#if WITH_EDITOR && UE_BUILD_DEVELOPMENT\n"


def generate(name, source, *, windward=False):
    raw = source.encode()
    allowed = (PINS[name],)
    if name == "Horizon.h":
        allowed += ("28d0547a0f757ce2ebd88faf77b8497212f13f2d",)
    if windward and name in WINDWARD:
        allowed = (WINDWARD[name], FLOW_HORIZON) if name == "Horizon.h" else (WINDWARD[name],)
    if sha1(b"blob %d\0" % len(raw)+raw).hexdigest() not in allowed:
        raise ValueError("Review changed camera and generation sources")
    if name == "Horizon.h":
        source = once(source, '#pragma once\n\n', '#pragma once\n#include "Performance/Perception/CutWindow.h"\n')
        # Use four existing blank lines within AIsland to preserve UHT offsets.
        for marker in ("    void Preview();", "    void ClearPreview();",
                       "    float GroundWetness(double ServerSeconds) const;",
                       "    float ElevationMetres(FVector2D Metres) const;"):
            source = once(source, marker+"\n\n", marker+"\n")
        return once(source, "    bool MeadowSettled=false;\n", "    bool MeadowSettled=false;\n"+IF+"""    Unwritten::Perception::FCutWindow CutWindow;
    void ContinueMeadow(const FVector& WorldEye,const FVector& Forward,float Delta);
#endif
""")
    if name == "Island.cpp":
        return once(source, "    MeadowTiles.Reset();", IF+"""    CutWindow.Cancel();
#endif
    MeadowTiles.Reset();""")
    if name == "Spindrift.cpp":
        anchor = "    BreakOnRock(*Coast,Eye,Forward,Now);"
        return once(source, anchor, IF+"""    if (Coast->CutWindow.Pending()) Coast->ContinueMeadow(Eye,Forward,Delta);
#endif
"""+anchor)
    source = once(source, '#include "Horizon.h"', '#include "Horizon.h"\n#include "Engine/World.h"')
    start = "    LastMeadowEye=Eye;"
    source = once(source, start, IF+"""    static const bool Study=FParse::Param(FCommandLine::Get(),TEXT("MeadowCutStudy")) &&
        FParse::Param(FCommandLine::Get(),TEXT("WaymarkTest")) &&
        FParse::Param(FCommandLine::Get(),TEXT("unattended")) &&
        FParse::Param(FCommandLine::Get(),TEXT("FleckShower")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("PerceptionStages"));
    const bool Trial=Study && !PreviewOnly && GetWorld()->WorldType==EWorldType::PIE &&
        GetNetMode()==NM_Standalone && Recipe.Version==5 && MeadowRange==48.f;
    const bool Cut=Trial && MeadowSettled && FVector::DistSquared(Eye,LastMeadowEye)>6000.*6000.;
    const bool SameView=Trial && Eye.Equals(LastMeadowEye,.01) && Look.Equals(LastMeadowLook,.00001);
#endif
"""+start)
    end = "    MeadowSettled=Added==Pending.Num();"
    source = once(source, end, end+"\n"+IF+"""    if (Trial && !MeadowSettled)
    {
        const FIntPoint Next=Pending[Added].Key;
        CutWindow.Plan(GFrameCounter,GetWorld()->GetTimeSeconds(),Cut,SameView,
                       MeadowTiles.Num(),Pending.Num()-Added,Next.X,Next.Y);
    }
    else CutWindow.Cancel();
#endif""")
    # Use an existing post-camera game-thread callback. The regular loop
    # owns scans, removals and settlement and will replan on its next tick.
    return source+"\n"+IF+"""void AIsland::ContinueMeadow(const FVector& WorldEye,const FVector& Forward,float Delta)
{
    check(IsInGameThread());
    FVector Eye=GetActorTransform().InverseTransformPosition(WorldEye);
    Eye.Z=0.;
    const FVector Look=GetActorTransform().InverseTransformVectorNoScale(Forward).GetSafeNormal2D();
    const bool Eligible=Ready && MeadowWind && Grass && Surface && !MeadowSettled &&
        GetWorld()->WorldType==EWorldType::PIE && GetNetMode()==NM_Standalone &&
        Recipe.Version==5 && MeadowRange==48.f && Delta>0.f && Delta<=1.f/30.f &&
        Look.Equals(LastMeadowLook,.00001) && Eye.Equals(LastMeadowEye,.01);
    const bool Room=CutWindow.Room(GFrameCounter,FPlatformTime::Seconds());
    CutWindow.Try(GFrameCounter,GetWorld()->GetTimeSeconds(),Eligible,MeadowTiles.Num(),Room,
        [this](int32 X,int32 Y)
        {
            const double Start=FPlatformTime::Seconds();
            const FIntPoint Key(X,Y);
            const auto* Grid=Surface->GetProcMeshSection(0);
            if (!Grid || Grid->ProcVertexBuffer.Num()<257*257 || MeadowTiles.Contains(Key)) return -1.;
            AddMeadowTile(*Grid,Key);
            const double Elapsed=(FPlatformTime::Seconds()-Start)*1.e6;
            const auto* Entry=MeadowTiles.Find(Key);
            if (!Entry) return -1.;
            UE_LOG(LogTemp,Display,TEXT("GENESIS_CUT_ADD us=%.3f over=%d populated=%d"),Elapsed,
                   int32(Elapsed>Unwritten::Meadow::TimeUs),int32(Entry->IsValid()));
            return Elapsed;
        });
}
#endif
"""


def patch(root=ROOT):
    version = verify_sources(root)
    if version not in ("080", "recipe7", "windward7"):
        raise ValueError("Review cut trial on the current island")
    parts = []
    for name in PINS:
        path = BASE+name
        original = (root/path).read_text(encoding="utf8")
        result = generate(name, original, windward=version == "windward7")
        parts.extend(difflib.unified_diff(original.splitlines(True), result.splitlines(True),
                                          "a/"+path, "b/"+path))
    return "".join(parts)


if __name__ == "__main__":
    sys.stdout.buffer.write(patch().encode())
