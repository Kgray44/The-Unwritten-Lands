"""Print an opt-in render-only experiment for Core. No shared files are written."""
import argparse
import difflib
from hashlib import sha256
from pathlib import Path
import re
import sys


ROOT = Path(__file__).resolve().parents[3]
FILE = "Source/UnwrittenLands/Creek.cpp"
HEADER = "Performance/Channel/FlowLayout.h"
START = "    if (Render && Tri.Num())\n    {\n"
LOG = "Course.Path[Course.Count-1].Along,P.Num(),Tri.Num()/3,Reverse,"
OLD = "32cedc65378c0dfbeb13e7a9b9aaecac5d2401b2ee0b1235368268506a983797"
BLOCK = """#if UE_BUILD_DEVELOPMENT
        if (FParse::Param(FCommandLine::Get(),TEXT("ChannelFlow")) &&
            GetWorld()->IsGameWorld() && GetNetMode()==NM_Standalone &&
            CreekMaterial->GetPathName()==TEXT("/Game/UnwrittenLands/Environment/M_CreekWake.M_CreekWake") &&
            WaterNodeCount>0 && WaterNodeCount<=Unwritten::Channel::MaxFlowVertices &&
            N.Num()==WaterNodeCount && WaterUV.Num()==WaterNodeCount && Color.Num()==WaterNodeCount)
        {
            TArray<int32> Remap;
            Remap.SetNumUninitialized(WaterNodeCount);
            const int32 Kept=Unwritten::Channel::PackFlow(P.GetData(),WaterNodeCount,
                {Tri.GetData(),size_t(Tri.Num())},{Remap.GetData(),size_t(Remap.Num())},
                [&](int32 I)
                {
                    const auto& C=Color[I];
                    return !N[I].ContainsNaN() && !WaterUV[I].ContainsNaN() &&
                        FMath::IsFinite(C.R) && FMath::IsFinite(C.G) &&
                        FMath::IsFinite(C.B) && FMath::IsFinite(C.A);
                },
                [&](int32 To,int32 From)
                {
                    P[To]=P[From]; N[To]=N[From]; WaterUV[To]=WaterUV[From]; Color[To]=Color[From];
                });
            P.SetNum(Kept,EAllowShrinking::No);
            N.SetNum(Kept,EAllowShrinking::No);
            WaterUV.SetNum(Kept,EAllowShrinking::No);
            Color.SetNum(Kept,EAllowShrinking::No);
        }
#endif
"""


def transform(text, nodes=False):
    # A material override on shingle downstream is independent. Refuse drift
    # in the region, surface, triangle, registration and stream setup.
    prefix, marker, tail = text.partition("    if (Render && Boulder)")
    remainder, end, _ = tail.partition("\n}\n")
    if (not marker or sha256(prefix.encode()).hexdigest() != OLD or
            text.count(START) != 1 or not end or remainder.count(LOG) != 1 or
            re.search(r"\b(?:P|N|Tri|WaterUV|Color|Tangent|Index|Trial)\b", remainder.replace(LOG, "")) or
            text.count(LOG) != 1 or "WaterNodeCount" in text):
        raise ValueError("Review creek setup and uses of P before generating")
    if nodes:
        from .Nodes.NodePatch import transform as with_nodes
        text = with_nodes(text)
    includes = "".join(f'#include "{header}"\n'
                       for header in ("Misc/CommandLine.h", "Misc/Parse.h", HEADER)
                       if f'#include "{header}"' not in text)
    first = '#include "Horizon.h"\n'
    text = text.replace(first, first + includes, 1)
    text = text.replace(START, "    const int32 WaterNodeCount=P.Num();\n" + START + BLOCK)
    return text.replace(LOG, LOG.replace("P.Num()", "WaterNodeCount"))


def with_measurements(text, observation=None):
    """Insert nonoverlapping phase markers outside the vertex and face loops."""
    include = '#include "Horizon.h"\n'
    text = text.replace(include, include + '#include "Performance/Channel/FlowProbe.h"\n', 1)
    scratch = observation or "PatchNodeIds.Num()"
    count = "P.Num()" if observation else "WaterNodeCount"
    marks = [
        ("    TMap<FIntPoint,int32> Index;", "Unwritten::Channel::FChannelProbe Trial;\n    Trial.Begin();"),
        ("    CreekBounds=CreekBounds.ExpandBy", "Trial.Mark(Trial.Walk);"),
        ("    BedIndices=MoveTemp(Stitched);", "Trial.Mark(Trial.Stitch);"),
        (START if observation else "    const int32 WaterNodeCount=", "Trial.Mark(Trial.Ground);"),
        ("        Tangent.Reserve(N.Num());", "Trial.Mark(Trial.Remap);"),
        ("        auto* Flow=NewObject", "Trial.Mark(Trial.Tangents);"),
        ("        Flow->CreateMeshSection_LinearColor", "Trial.Mark(Trial.Register);"),
        ("        Flow->SetMaterial(0,CreekMaterial);", f"""Trial.Mark(Trial.Create);
        Trial.Report(*Flow,Bed,BedIndices,{count},P.Num(),Tri.Num(),Index.Num(),{scratch});"""),
        ("        if (!Pebbles.IsEmpty())", "Trial.Stones(Pebbles);"),
    ]
    if observation:
        # The two observed revisions never remap. Keep this field zero.
        marks = [(at, mark) for at, mark in marks if mark != "Trial.Mark(Trial.Remap);"]
    elif text.count("TArray<int32> PatchNodeIds;") != 1:
        raise ValueError("Use --nodes to include the common measurement controls")
    for anchor, statement in marks:
        if text.count(anchor) != 1:
            raise ValueError("Unexpected creek timing anchor")
        pad = anchor[:len(anchor)-len(anchor.lstrip())]
        text = text.replace(anchor, "#if UE_BUILD_DEVELOPMENT\n"+pad+statement+"\n#endif\n"+anchor)
    return text


def observe(old):
    # Refuse to apply the old opt-in proposal over Core's own implementation.
    reviewed = {
        "9e16fe1b8d502734a2eb547b0dd69adf982e379f0dbc2377e507ccc6e604390f": "0",
        "10f214b2c46f6de3dd1620f521191b3741a3120d7cfa72863916fd049ff9e687": "PatchIds.Num()",
    }
    scratch = reviewed.get(sha256(old.encode()).hexdigest())
    if not scratch:
        raise ValueError("Observation requires the reviewed 040 or 041 creek source")
    return with_measurements(old, observation=scratch)


def generate(root=ROOT, nodes=False, probe=False, audit=False, observe_only=False):
    old = (root / FILE).read_text(encoding="utf-8")
    if observe_only and (nodes or audit):
        raise ValueError("Observation is independent of the proposed algorithms")
    new = observe(old) if observe_only else transform(old, nodes)
    if audit:
        new = with_measurements(new)
    if probe:
        return new
    return "".join(difflib.unified_diff(old.splitlines(True), new.splitlines(True),
                                        "a/" + FILE, "b/" + FILE))


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--root", type=Path, default=ROOT)
    cli.add_argument("--nodes", action="store_true", help="Also include the independent node cache trial")
    cli.add_argument("--audit", action="store_true", help="Include optional verification and cost logging with --nodes")
    cli.add_argument("--probe", action="store_true", help="Print the complete candidate translation unit")
    cli.add_argument("--observe-only", action="store_true", help="Trace 040 or 041 without changing the algorithms")
    try:
        sys.stdout.buffer.write(generate(**vars(cli.parse_args())).encode("utf-8"))
    except (OSError, ValueError) as exc:
        cli.error(str(exc))
