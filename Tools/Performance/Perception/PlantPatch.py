"""Print a complete, separate 076–077 editor diagnostic. Never modify gameplay files."""
import difflib
from hashlib import sha1
import sys

from . import StagePatch as stage
from Tools.Performance.Meadow.MeadowPatch import once

BUILD = "Source/UnwrittenLands/Island.cpp"
PATHS = (*stage.PINS, stage.KeyPatch.OBSERVER, BUILD)


def meadow(text):
    # TArray remains live. Never reconstruct transforms from HISM matrices.
    line = "    if (Plants.IsEmpty()) return;"
    text = once(text, line, stage.IF+"""    auto Recorder=Timed ? MeadowRecorder.Pin() : nullptr;
    if (Recorder && Plants.IsEmpty())
        Recorder->Record(GFrameCounter,{Key.X,Key.Y,0},0,[](unsigned)
        {
            return Unwritten::Perception::FPlantJournal::FValues{};
        });
#endif
"""+line)
    line = "    if (Timed) MeadowClock.Registering(FPlatformTime::Seconds());"
    return once(text, line, """    if (Recorder)
        Recorder->Record(GFrameCounter,{Key.X,Key.Y,uint32(Plants.Num())},Batch->InstancingRandomSeed,
            [&Plants](unsigned I)
            {
                const auto& Transform=Plants[int32(I)];
                const auto T=Transform.GetTranslation();
                const auto Q=Transform.GetRotation();
                const auto S=Transform.GetScale3D();
                return Unwritten::Perception::FPlantJournal::FValues{
                    T.X,T.Y,T.Z,Q.X,Q.Y,Q.Z,Q.W,S.X,S.Y,S.Z};
            });
"""+line)


def audit(text):
    text = once(text, '#include "StageJournal.h"', '''#include "StageJournal.h"
#include "PlantJournal.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"''')
    text = once(text, "    TUniquePtr<FStageJournal> Stages;", """    TUniquePtr<FStageJournal> Stages;
    TSharedPtr<FPlantJournal> Recorder;
    TWeakObjectPtr<UStaticMesh> Mesh;
    TWeakObjectPtr<UMaterialInterface> Surface;
    int32 Seed{};
    float Radius{}, Relief{}, Range{}, Clearance{}, Cover{};
    bool Slope{};""")
    text = once(text, "bool Observe(const TIsland& Land,", "bool Observe(TIsland& Land,")
    text = once(text, "        if (!Started)", """        const auto Material=[&]() -> UMaterialInterface*
        {
            if (auto* Wind=Land.AuditMeadowWind()) return Wind;
            if (Land.GrassOverride) return Land.GrassOverride.Get();
            return Land.Grass->GetMaterial(0);
        };
        if (!Started)""")
    text = once(text, "            WorldId=Land.WorldId;", """            if (FParse::Param(FCommandLine::Get(),TEXT("PerceptionPlants")))
            {
                if (!Stages || Land.MeadowRecorder.IsValid()) return false;
                Recorder=MakeShared<FPlantJournal>();
                Land.MeadowRecorder=Recorder;
                Mesh=Land.Grass.Get();
                Surface=Material();
                Seed=Land.Recipe.Seed;
                Radius=Land.Recipe.Radius;
                Relief=Land.Recipe.Relief;
                Range=Land.MeadowRange;
                Clearance=Land.GrassWindClearance;
                Cover=Land.GrassCover;
                Slope=Land.FollowGrassSlope;
            }
            WorldId=Land.WorldId;""")
    text = once(text, "        const auto& Map=Land.AuditMeadowKeys();", """        if (Recorder && (Land.MeadowRecorder.Pin()!=Recorder || !Mesh.IsValid() || !Surface.IsValid() ||
            Mesh.Get()!=Land.Grass.Get() || Surface.Get()!=Material() || Seed!=Land.Recipe.Seed ||
            Radius!=Land.Recipe.Radius || Relief!=Land.Recipe.Relief || Range!=Land.MeadowRange ||
            Clearance!=Land.GrassWindClearance || Cover!=Land.GrassCover || Slope!=Land.FollowGrassSlope))
            return false;
        const auto& Map=Land.AuditMeadowKeys();""")
    text = once(text, "                Members[Populated++]=Part;", """                if (Recorder && Part->GetMaterial(0)!=Surface.Get()) return false;
                Members[Populated++]=Part;""")
    text = once(text, "Row.Unknown,Row.Instances);", """Row.Unknown,Row.Instances,
                                          Recorder ? &Recorder->Changes : nullptr);""")
    text = once(text, "        return Journal.Push(", """        if (Recorder && !Recorder->Push(Row.Frame,*Counts,std::span(Scratch).first(Used))) return false;
        return Journal.Push(""")
    return once(text, "        if (Stages)\n", """        if (Recorder)
        {
            const auto P=Recorder->Collect(Start,Raw,*Report);
            if (!P) return false;
            UE_LOG(LogTemp,Display,TEXT("GENESIS_TILE_PLANTS role=%s n=%u exact=%u changed=%u missing=%u oversize=%u"),
                   Label,Reference.Samples,P->Exact,P->Changed,P->Missing,P->Oversize);
        }
        if (Stages)
""")


def generate(path, text):
    if path == BUILD:
        data = text.encode()
        if sha1(b"blob %d\0" % len(data)+data).hexdigest() != "2e3b1a90781f9203c2b299f2b28539d2346c9fb1":
            raise ValueError("Review changed generation boundary")
        line = "    MeadowTiles.Reset();"
        return once(text, line, stage.IF+"    MeadowRecorder.Reset();\n#endif\n"+line)
    result = stage.generate(path, text)
    if path == stage.KeyPatch.ISLAND:
        result = once(result, 'Perception/TileClock.h"', 'Perception/PlantJournal.h"')
        # Retain GENERATED_BODY line numbers. A rebuild invalidates the weak
        # link even if recipe, world ID and terrain digest all repeat.
        for line in ("    float GroundWetness(double ServerSeconds) const;", "    void Preview();"):
            result = once(result, line+"\n\n", line+"\n")
        return once(result, "    Unwritten::Perception::FTileClock MeadowClock;", """    Unwritten::Perception::FTileClock MeadowClock;
    TWeakPtr<Unwritten::Perception::FPlantJournal> MeadowRecorder;
    auto* AuditMeadowWind() const { return MeadowWind.Get(); }""")
    if path == stage.KeyPatch.OBSERVER:
        return once(result, "const AIsland* Land=Island.Get();", "AIsland* Land=Island.Get();")
    if path == stage.MEADOW:
        return meadow(result)
    if path == stage.AUDIT:
        return audit(result)
    raise ValueError("Unreviewed diagnostic path")


def patch(root=stage.ObserverPatch.ViewTrial.ROOT):
    if stage.verify_sources(root) not in ("076", "077", "080", "recipe7", "windward7"):
        raise ValueError("Review plant recorder with the selected island")
    chunks = [stage.ObserverPatch.patch(root)]
    for path in PATHS:
        before = (root/path).read_text(encoding="utf8")
        after = generate(path, before)
        chunks.extend(difflib.unified_diff(before.splitlines(True), after.splitlines(True),
                                           "a/"+path, "b/"+path))
    return "".join(chunks)


if __name__ == "__main__":
    sys.stdout.buffer.write(patch().encode("utf8"))
