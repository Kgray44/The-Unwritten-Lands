"""Print one complete, editor-only 073–077 timing experiment. Never apply it."""
import difflib
from hashlib import sha1
import sys

from . import KeyPatch, ObserverPatch
from .MeadowReplay import verify_sources
from Tools.Performance.Meadow.MeadowPatch import once

MEADOW = "Source/UnwrittenLands/Meadow.cpp"
AUDIT = "Source/UnwrittenLands/Performance/Perception/KeyAudit.h"
PINS = {MEADOW: "46df23f7aa2dd8be979d90793ce39babba798cf8",
        AUDIT: "060c4cc70fdb022d798adee06566444661c75307",
        KeyPatch.ISLAND: "de942c9c8048549ce4263051c6f8ebed07078bc6"}
IF = "#if WITH_EDITOR && UE_BUILD_DEVELOPMENT\n"


def meadow(source):
    def insert(anchor, code, before=True):
        nonlocal source
        block = IF+code+"\n#endif\n"
        source = once(source, anchor+"\n", block+anchor+"\n" if before else anchor+"\n"+block)

    insert("constexpr int32 TileMetres=12;", """bool MeasureMeadowStages()
{
    static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("PerceptionStages")) &&
        FParse::Param(FCommandLine::Get(),TEXT("PerceptionAudit")) &&
        FParse::Param(FCommandLine::Get(),TEXT("PerceptionKeys")) &&
        FParse::Param(FCommandLine::Get(),TEXT("ViewAudit"));
    return Enabled;
}""")
    insert("    Eye.Z=0.;", """    const bool Timed=!PreviewOnly && MeasureMeadowStages();
    if (Timed) MeadowClock.Begin(GFrameCounter,FPlatformTime::Seconds());""")
    condition = "        FVector::DistSquared(Look,LastMeadowLook)<.008)"
    source = once(source, condition+" return;", condition+"\n    {\n"+IF+
                  "        if (Timed) MeadowClock.End(FPlatformTime::Seconds());\n#endif\n        return;\n    }")
    insert("    LastMeadowEye=Eye;", "    if (Timed) MeadowClock.Scan();")
    insert("        if (auto* Old=It.Value().Get())", """        bool DestroyedBatch=false;
        if (Timed) MeadowClock.Removing(FPlatformTime::Seconds());""")
    insert("            Old->DestroyComponent();", "            DestroyedBatch=true;", False)
    insert("        It.RemoveCurrent();",
           "        if (Timed) MeadowClock.Removed(FPlatformTime::Seconds(),DestroyedBatch);", False)
    insert("        AddMeadowTile(Grid,Item.Key);", "        if (Timed) MeadowClock.Generating(FPlatformTime::Seconds());")
    insert("    MeadowSettled=Added==Pending.Num();", "    if (Timed) MeadowClock.End(FPlatformTime::Seconds());", False)
    # Preview calls run before capture. Only time a tile with an open tick.
    insert("    if (Plants.IsEmpty()) return;", """    const bool Timed=MeasureMeadowStages() && MeadowClock.GeneratingAt(GFrameCounter);
    if (Timed) MeadowClock.Placed(FPlatformTime::Seconds(),uint32(Plants.Num()));""")
    line = "    Batch->RegisterComponent();"
    insert(line, "    if (Timed) MeadowClock.Registering(FPlatformTime::Seconds());")
    insert(line, "    if (Timed) MeadowClock.Registered(FPlatformTime::Seconds());", False)
    insert("    Batch->AddInstances(Plants,false,false,false);",
           "    if (Timed) MeadowClock.Submitted(FPlatformTime::Seconds());", False)
    return source


def audit(source):
    source = once(source, '#include "TileLedger.h"', '''#include "StageJournal.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"''')
    source = once(source, "    FKeyJournal Journal;", """    FKeyJournal Journal;
    TUniquePtr<FStageJournal> Stages;""")
    source = once(source, "            WorldId=Land.WorldId;", """            if (FParse::Param(FCommandLine::Get(),TEXT("PerceptionStages")))
                Stages=MakeUnique<FStageJournal>();
            WorldId=Land.WorldId;""")
    source = once(source, "        return Counts && Journal.Push(", """        if (!Counts || (Stages && !Stages->Push(Land.MeadowClock,Row.Frame,*Counts))) return false;
        return Journal.Push(""")
    return once(source, "        const auto& S=Report->Sum;", """        if (Stages)
        {
            const auto T=Stages->Collect(Start,Raw,*Report);
            if (!T) return false;
            const auto& C=T->Sum;
            UE_LOG(LogTemp,Display,TEXT("GENESIS_TILE_STAGES role=%s n=%u updates=%u scans=%u removed=%u destroyed=%u generated=%u batches=%u plants=%u update=%.6f peak=%.6f retire=%.6f place=%.6f setup=%.6f reg=%.6f submit=%.6f"),
                   Label,Reference.Samples,C.Updates,C.Scans,C.Removed,C.Destroyed,C.Generated,C.Batches,C.Plants,
                   C.Update,T->Peak,C.Retirement,C.Placement,C.Setup,C.Registration,C.Submission);
        }
        const auto& S=Report->Sum;""")


def generate(path, text):
    if path == KeyPatch.OBSERVER:
        return KeyPatch.generate(path, text)
    data = text.encode("utf8")
    accepted = KeyPatch.PINS[path][1:] if path == KeyPatch.ISLAND else (PINS[path],)
    if path == AUDIT:
        accepted += ("424dfb382e84f948956845b3110e13b9e32712d7",)
    if sha1(b"blob %d\0" % len(data)+data).hexdigest() not in accepted:
        raise ValueError("Review changed stage diagnostic inputs")
    if path == MEADOW:
        return meadow(text)
    if path == AUDIT:
        return audit(text)
    text = KeyPatch.generate(path, text)
    text = once(text, "#pragma once\n\n", '#pragma once\n#include "Performance/Perception/TileClock.h"\n')
    # Reuse the blank line just before the public editor block.
    return once(text, "\n\n#if WITH_EDITOR\n", "\n#if WITH_EDITOR\n    Unwritten::Perception::FTileClock MeadowClock;\n")


def patch(root=ObserverPatch.ViewTrial.ROOT):
    verify_sources(root)
    chunks = [ObserverPatch.patch(root)]
    for path in (*PINS, KeyPatch.OBSERVER):
        before = (root/path).read_text(encoding="utf8")
        after = generate(path, before)
        chunks.extend(difflib.unified_diff(before.splitlines(True), after.splitlines(True),
                                           "a/"+path, "b/"+path))
    return "".join(chunks)


if __name__ == "__main__":
    sys.stdout.buffer.write(patch().encode("utf8"))
