"""Print an opt-in O05 review diff. Never launch UE, write files or apply edits."""
import argparse
import difflib
import hashlib
from pathlib import Path
import sys


SOURCE = "Source/UnwrittenLands/"
BLOBS = {
    "Spindrift.cpp": {"8eb0488458dd9aa50038d592e0a9381a184c67ad"},
    "Rainfall.cpp": {"57b6966d24c3425ca44ec9bedcba676d3020b23e",
                     "40a85b584460412e6072a22634dd6e0a0d992548",  # 039 body splash
                     "f8dff7364629eee2eb26bf545e388a5207119981"},  # 040 airborne streak
}
ROOT = Path(__file__).resolve().parents[4]

# Local macros are undefined after each translation unit, including in unity builds.
PREAMBLE = r'''
#if UE_BUILD_DEVELOPMENT
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "ProfilingDebugging/CsvProfiler.h"
#define UL_MOTION_BEGIN(Tag) \
    [[maybe_unused]] static const bool bMotionTrace=FParse::Param(FCommandLine::Get(),TEXT("MotionTrace")); \
    UL_MOTION_SCOPE(Tag)
#if CSV_PROFILER_STATS
@CATEGORY@
#define UL_MOTION_SCOPE(Tag) \
    TRACE_CPUPROFILER_EVENT_SCOPE_CONDITIONAL(Tag,bMotionTrace); \
    CSV_SCOPED_TIMING_STAT_CONDITIONAL(ULMotion,Tag,bMotionTrace)
#define UL_MOTION_COUNT(Tag,Value) \
    do { if (bMotionTrace) { CSV_CUSTOM_STAT(ULMotion,Tag,int32(Value),ECsvCustomStatOp::Accumulate); } } while (false)
#else
#define UL_MOTION_SCOPE(Tag) TRACE_CPUPROFILER_EVENT_SCOPE_CONDITIONAL(Tag,bMotionTrace)
#define UL_MOTION_COUNT(Tag,Value)
#endif
#else
#define UL_MOTION_BEGIN(Tag)
#define UL_MOTION_SCOPE(Tag)
#define UL_MOTION_COUNT(Tag,Value)
#endif
'''
END = '''
#undef UL_MOTION_BEGIN
#undef UL_MOTION_SCOPE
#undef UL_MOTION_COUNT
'''


def wrap(source, start, stop, tag):
    """Scope existing lines as a unit, with no per-particle probes."""
    if source.count(start) != 1 or source.count(stop) != 1:
        raise ValueError(f"Unexpected anchors for {tag}")
    left = source.index(start)
    right = source.index(stop)
    if left >= right:
        raise ValueError(f"Reversed anchors for {tag}")
    pad = start[:len(start) - len(start.lstrip())]
    return (source[:left] + pad + "{\n" + pad + "    UL_MOTION_SCOPE(" + tag + ");\n"
            + source[left:right] + pad + "}\n" + source[right:])


def instrument(name, text):
    raw = text.encode("utf-8")
    blob = hashlib.sha1(f"blob {len(raw)}\0".encode("ascii") + raw).hexdigest()
    if blob not in BLOBS[name]:
        raise ValueError(f"{name} changed, review scope boundaries before generating")

    def before(anchor, extra):
        nonlocal text
        if text.count(anchor) != 1:
            raise ValueError(f"Expected one anchor in {name}")
        text = text.replace(anchor, extra + anchor)

    if name == "Spindrift.cpp":
        pre = '#include "Misc/CommandLine.h"\n#include "Misc/Parse.h"\n'
        pre += PREAMBLE.replace("@CATEGORY@", "CSV_DEFINE_CATEGORY(ULMotion,false);")
        before("\nUSpindrift::USpindrift(", pre)
        before("    const auto* Camera=UGameplayStatics::GetPlayerCameraManager(this,0);\n    if (!Camera",
               "    UL_MOTION_BEGIN(UL_Footfall);\n    UL_MOTION_COUNT(FootfallCalls,1);\n")
        text = wrap(text, "    for (int32 I=0; I<Number; ++I)",
                    '    if (FParse::Param(FCommandLine::Get(),TEXT("WadeTest")))', "UL_FootfallEmit")
        before('    if (FParse::Param(FCommandLine::Get(),TEXT("WadeTest")))',
               "    UL_MOTION_COUNT(FootfallInRange,1);\n    UL_MOTION_COUNT(FootfallEmitted,Number);\n")
        before("    TArray<int32> Indices;", "    UL_MOTION_BEGIN(UL_SprayInitialize);\n")
        before("    CreateMeshSection(0,", "    UL_MOTION_COUNT(SprayCreates,1);\n    UL_MOTION_SCOPE(UL_SprayCreate);\n")
        before("    Super::TickComponent(", "    UL_MOTION_BEGIN(UL_SpindriftTick);\n    UL_MOTION_COUNT(TickCalls,1);\n")
        before("    auto Rand=[&](float A,float B){return float(Stream.",
               "    UL_MOTION_SCOPE(UL_Spray);\n    UL_MOTION_COUNT(SprayTicks,1);\n")
        before("        const float Local=Coast->GustAt(Eye,Now,.35f);",
               "        UL_MOTION_SCOPE(UL_SprayEmit);\n        UL_MOTION_COUNT(EmitterCalls,1);\n")
        before("    }\n    if (!Drops.Num())", "        UL_MOTION_COUNT(SprayBursts,Bursts);\n")
        text = wrap(text, "    for (int32 i=Drops.Num()-1;", "    UpdateMeshSection(0,", "UL_SprayPrepare")
        text = wrap(text, "    UpdateMeshSection(0,", "    if (Now-LastLog", "UL_SprayUpdate")
        before("    if (Now-LastLog", "    UL_MOTION_COUNT(SprayUpdates,1);\n"
               "    UL_MOTION_COUNT(SprayWrittenQuads,Count/4);\n"
               "    UL_MOTION_COUNT(SpraySubmittedQuads,Positions.Num()/4);\n")
    else:
        before("\nvoid USpindrift::Rainfall(", PREAMBLE.replace("@CATEGORY@", "CSV_DECLARE_CATEGORY_EXTERN(ULMotion);"))
        before("    static const bool Audit=", "    UL_MOTION_BEGIN(UL_Rainfall);\n    UL_MOTION_COUNT(RainCalls,1);\n")
        before("        FRandomStream Seed(18859);", "        UL_MOTION_SCOPE(UL_RainInitialize);\n")
        text = wrap(text, "    // Sample the exposed animated skeleton", "    const double Submit=Audit",
                    "UL_RainPrepare")
        before("        // UE requires an unchanged vertex count",
               "        UL_MOTION_SCOPE(UL_RainRebuild);\n")
        before("        CreateMeshSection(1,", "        UL_MOTION_COUNT(RainCreates,1);\n"
               "        UL_MOTION_SCOPE(UL_RainCreate);\n")
        text = wrap(text, "        UpdateMeshSection(1,", "        if (!Raining)", "UL_RainUpdate")
        before("        if (!Raining) SetMeshSectionVisible", "        UL_MOTION_COUNT(RainUpdates,1);\n")
        before("    Raining=true;", "    UL_MOTION_COUNT(RainWrittenQuads,Written/4);\n"
               "    UL_MOTION_COUNT(RainSubmittedQuads,RainVertices.Num()/4);\n")
    return text + END


def generate(root=ROOT, probe=None):
    chunks = []
    for name in BLOBS:
        path = SOURCE + name
        original = (root / path).read_text(encoding="utf-8")
        candidate = instrument(name, original)
        if name == probe:
            return candidate
        chunks.extend(difflib.unified_diff(original.splitlines(True), candidate.splitlines(True),
                                           "a/" + path, "b/" + path))
    return "".join(chunks)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument("--probe", choices=BLOBS)
    args = parser.parse_args()
    try:
        sys.stdout.buffer.write(generate(args.root, args.probe).encode("utf-8"))
    except (OSError, ValueError) as error:
        parser.error(str(error))
