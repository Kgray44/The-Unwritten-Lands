"""Print-only Core integration proposal. Disabled-by-default CSV category for packaged CPU work.

This is a separate -csvCategories=ULWorld attribution pass. Keep the control
free of this category. Timers nest and can affect the measured work budget.
Run from the checkout being reviewed. No files are written by this module.
"""
from difflib import unified_diff
from pathlib import Path
import sys

CATEGORY = "ULWorld"
ISLAND = "Island.cpp"
MEADOW = "Meadow.cpp"
SOUND = "CoastSound.cpp"
FUNCTIONS = {
    ISLAND: {
        "void AIsland::Build()": "IslandBuild",
        "void AIsland::Populate(const TArray<FVector>& Points)": "Populate",
        "void AIsland::Tick(float DeltaSeconds)": "IslandTick",
        "void AIsland::ApplyWeather(double Time, double Now, float Elapsed)": "WetnessAndWind",
    },
    MEADOW: {
        "void AIsland::IndexStones(const TArray<FTransform>& Instances)": "IndexStones",
        "void AIsland::UpdateMeadow(const FProcMeshSection& Grid,FVector Eye,FVector Look,bool PreviewOnly)": "MeadowUpdate",
        "void AIsland::PlaceMeadow(const FProcMeshSection& Grid,FIntPoint Key,TArray<FTransform>& Plants)": "MeadowPlacement",
        "void AIsland::AddMeadowTile(const FProcMeshSection& Grid,FIntPoint Key)": "MeadowAddition",
    },
    SOUND: {"void AHorizonController::Listen(ACharacter* Walker, float Delta)": "Listen"},
}
CALLS = {
    ISLAND: {
        "BuildCreek(P,Bed,BedFaces,Normals,BedUV,Banks,Color,Tangents);": "CreekBuild",
        "OceanMesh->CreateMeshSection_LinearColor(0,WaterP,Triangles,Normals,UV,SignedUV,{},{},Depth,{},false);": "OceanSection",
        "Scatter(Spruce,1,Recipe.Version>=2 ? 3.65 : 8.,35000,true);": "FirPopulation",
        "Scatter(Boulder,2,5.5,20000,false);": "RockPopulation",
        "Batch->RegisterComponent();": "GroveRegister",
        "Batch->AddInstances(Instances,false,false,false);": "GroveSubmit",
        "UpdateShore(Time);": "ShoreUpdate",
        "UpdateClouds(Time,Now);": "CloudUpdate",
    },
    MEADOW: {
        "Old->DestroyComponent();": "MeadowDestroy",
        "Batch->RegisterComponent();": "MeadowRegister",
        "Batch->AddInstances(Plants,false,false,false);": "MeadowSubmit",
    },
}
EXTRA = {"TRACE_CPUPROFILER_EVENT_SCOPE_CONDITIONAL(GenesisGroundSection,Probe.Audit);": "GroundSection"}
TAGS = tuple(t for group in (*FUNCTIONS.values(), *CALLS.values(), EXTRA) for t in group.values())


def scope(name):
    return f"CSV_SCOPED_TIMING_STAT({CATEGORY},{name});"


def weave(file, source):
    if CATEGORY in source or source.count('#include "Horizon.h"') != 1:
        raise ValueError(f"Already instrumented or unknown header in {file}")
    lines = source.splitlines()
    ops = []
    def at(needle):
        rows = [i for i,v in enumerate(lines) if v.strip() == needle]
        if len(rows) != 1:
            raise ValueError(f"Review {file} anchor: {needle}")
        return rows[0]
    # Include the profiler after the project's normal header block.
    kind = "CSV_DEFINE_CATEGORY(ULWorld,false);" if file == ISLAND else "CSV_DECLARE_CATEGORY_EXTERN(ULWorld);"
    after = at('#include "Horizon.h"') + 1
    ops.append((after, after, ['#include "ProfilingDebugging/CsvProfiler.h"', kind]))
    for func, tag in FUNCTIONS[file].items():
        pos = at(func)+1
        if lines[pos] != "{":
            raise ValueError("Review function body")
        ops.append((pos+1, pos+1, ["    "+scope(tag)]))
    if file == ISLAND:
        for prefix, tag in EXTRA.items():
            pos = at(prefix)
            ops.append((pos, pos, ["        "+scope(tag)]))
    for line, tag in CALLS.get(file, {}).items():
        pos = at(line)
        indent = " "*(len(lines[pos])-len(lines[pos].lstrip(" ")))
        ops.append((pos, pos+1, [indent+"{", indent+"    "+scope(tag), indent+"    "+line, indent+"}"]))
    for start, end, insert in sorted(ops, reverse=True):
        lines[start:end] = insert
    return "\n".join(lines)+"\n"


def proposal(root):
    diff = []
    for file in FUNCTIONS:
        filename = "Source/UnwrittenLands/"+file
        original = (root/filename).read_text(encoding="utf-8")
        patched = weave(file, original)
        diff.extend(unified_diff(original.splitlines(True), patched.splitlines(True),
                                 fromfile="a/"+filename, tofile="b/"+filename))
    return "".join(diff)


if __name__ == "__main__":
    sys.stdout.buffer.write(proposal(Path.cwd()).encode("utf-8"))
