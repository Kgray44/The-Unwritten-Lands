"""Print the standalone read-only sprint timing and capacity trial for Core review.

Never apply this to a running project or combine it with the paired observer.
"""
import difflib
from hashlib import sha1
from pathlib import Path
import sys

from Tools.Performance.Meadow.MeadowPatch import once
from . import StagePatch as S

ROOT = Path(__file__).resolve().parents[3]


def generate(source):
    raw = source.encode()
    if sha1(b"blob %d\0" % len(raw)+raw).hexdigest() != S.PINS[S.MEADOW]:
        raise ValueError("Review changed native meadow inputs")

    def insert(line, code, after=False):
        nonlocal source
        section = S.IF+code+"\n#endif\n"
        anchor = line+"\n"
        source = once(source, anchor, anchor+section if after else section+anchor)

    insert('#include "PhysicsEngine/BodySetup.h"', '#include "Performance/Perception/TurnWorkUE.h"', True)
    insert("    Eye.Z=0.;", """    using Unwritten::Perception::FTurnScope;
    FTurnScope TurnScope(!PreviewOnly && FTurnScope::Enabled() && GetWorld() &&
        GetWorld()->WorldType==EWorldType::PIE && GetNetMode()==NM_Standalone &&
        Ready && Recipe.Version==7 && Digest==0x84a44bd3u);
    auto* Work=FTurnScope::Get();""")
    end = "    if (Work) TurnScope.Emit(GetWorld()->GetTimeSeconds(),MeadowTiles.Num(),Eye,Look,"
    idle = end+"0,[](int32){ return FIntPoint(0,0); });"
    condition = "        FVector::DistSquared(Look,LastMeadowLook)<.008)"
    source = once(source, condition+" return;", condition+"\n    {\n"+S.IF+"    "+idle+
                  "\n#endif\n        return;\n    }")
    insert("    LastMeadowEye=Eye;", "    if (Work) Work->Clock.Scan();")
    insert("        if (auto* Old=It.Value().Get())", """        bool DestroyedBatch=false;
        if (Work) Work->Removing(It.Key().X,It.Key().Y,FPlatformTime::Seconds());""")
    insert("            Old->DestroyComponent();", "            DestroyedBatch=true;", True)
    insert("        It.RemoveCurrent();",
           "        if (Work) Work->Clock.Removed(FPlatformTime::Seconds(),DestroyedBatch);", True)
    insert("        AddMeadowTile(Grid,Item.Key);", "        if (Work) Work->Generating(FPlatformTime::Seconds());")
    insert("    MeadowSettled=Added==Pending.Num();",
           end+"Pending.Num()-Added,\n        [&Pending,Added](int32 I){ return Pending[Added+I].Key; });", True)
    insert("    if (Plants.IsEmpty()) return;", """    auto* Work=Unwritten::Perception::FTurnScope::Get();
    if (Work)
    {
        const double PlacedAt=FPlatformTime::Seconds();
        Work->Placed(PlacedAt,Key.X,Key.Y,uint32(Plants.Num()),uint32(Plants.Max()),
                     Plants.GetAllocatedSize(),uint32(sizeof(FTransform)));
        if (Plants.IsEmpty()) Unwritten::Perception::FTurnScope::Observe(Plants,0);
    }""")
    register = "    Batch->RegisterComponent();"
    insert(register, "    if (Work) Work->Clock.Registering(FPlatformTime::Seconds());")
    insert(register, "    if (Work) Work->Clock.Registered(FPlatformTime::Seconds());", True)
    insert("    Batch->AddInstances(Plants,false,false,false);",
           "    if (Work) Unwritten::Perception::FTurnScope::Observe(Plants,Batch->InstancingRandomSeed);")
    insert("    Batch->AddInstances(Plants,false,false,false);", """    if (Work)
    {
        const double SubmittedAt=FPlatformTime::Seconds();
        const auto& Instances=Batch->PerInstanceSMData;
        Work->Submitted(SubmittedAt,uint32(Instances.Num()),Instances.GetAllocatedSize(),
                        uint32(sizeof(FInstancedStaticMeshInstanceData)));
    }""", True)
    return source


def patch(root=ROOT):
    if S.verify_sources(root) != "windward7":
        raise ValueError("Require reviewed Windward sources")
    path = S.MEADOW
    text = (root/path).read_text(encoding="utf8")
    return "".join(difflib.unified_diff(text.splitlines(True), generate(text).splitlines(True),
                                        "a/"+path, "b/"+path))


if __name__ == "__main__":
    sys.stdout.buffer.write(patch().encode())
