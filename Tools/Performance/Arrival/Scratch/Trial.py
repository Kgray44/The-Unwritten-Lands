"""Emit a review diff for the measured 049 staging path. Never writes to a project."""
import argparse
import difflib
from hashlib import sha1, sha256
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[4]
SOURCE = Path("Source/UnwrittenLands")
ISLAND = SOURCE/"Island.cpp"
HEADER = SOURCE/"Performance/Arrival/Scratch.h"
PINS = {ISLAND: {"7191e623379e2529ce585eeb7d2245e601fcc23b", "c2b5d896a65407fc0576c11a64329c9e4f620dff",
                 "cd0c0c551355e76a4738e360897440c1e4cfcc1a", "e4cc310bbc8e64244518f43f45b0db8741044f43",
                 "3dbfee80ed18832f05bb5dc638faa85bf41ac26b", "667746b01d635b0acd652fea56b1841579bca1d6",
                 "428c4f52f7e571001bbeeec726e99adbcf5792ca"},
        SOURCE/"Performance/Ground/GroundProbe.h": {"5f3ef4189425b82bc12db080001583ac425b709f"}}
# The 5.9 implementation forwards the normals and uses +Z without a matching array.
# Review both fallback semantics and FVector::UpVector after any engine revision.
ENGINE = {
    "Plugins/Runtime/ProceduralMeshComponent/Source/ProceduralMeshComponent/Private/ProceduralMeshComponent.cpp":
        "52f444aa7fc942dd318a6c95dada98608a86cf149906483143c6ac7a17f38c66",
    "Source/Runtime/Core/Private/Math/UnrealMath.cpp":
        "d6a1d47ef0cf9369a3bcfa933be1cabf816774835f3ec07c8b0be6a38e617673",
}

HELPER = '''#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
#include "Performance/Arrival/Scratch.h"

namespace Unwritten::Arrival
{
struct FArrivalAudit : FScratch
{
    void Activate(const Ground::FGroundProbe& Probe)
    {
        const auto* Args=FCommandLine::Get();
        if (!Probe.Stage || !FParse::Param(Args,TEXT("unattended")) ||
            !FParse::Param(Args,TEXT("CreekReview")) || !FParse::Param(Args,TEXT("BedFingerprint")) ||
            FParse::Param(Args,TEXT("GlintSaved"))==FParse::Param(Args,TEXT("StormGlintSaved")) ||
            FParse::Param(Args,TEXT("GroundVerify"))==FParse::Param(Args,TEXT("GroundAudit"))) return;
        const bool Control=FParse::Param(Args,TEXT("ArrivalControl"));
        const bool Skip=FParse::Param(Args,TEXT("ArrivalNormals"));
        const bool Release=FParse::Param(Args,TEXT("ArrivalPoints"));
        const bool Both=FParse::Param(Args,TEXT("ArrivalBoth"));
        if (int(Control)+int(Skip)+int(Release)+int(Both)!=1) return;
        Arm=Control ? EArm::Control : Skip ? EArm::Normals : Release ? EArm::Points : EArm::Both;
    }

    // Construct before Probe so this receipt follows the complete scope timer.
    ~FArrivalAudit()
    {
        if (Arm!=EArm::Off && BeforePoints)
        {
            UE_LOG(LogTemp,Display,TEXT("GENESIS_ARRIVAL arm=%d ocean=%d normal_bytes=%llu before_points=%llu after_points=%llu"),
                int(Arm),OceanVertices,static_cast<unsigned long long>(NormalBytes),
                static_cast<unsigned long long>(BeforePoints),static_cast<unsigned long long>(AfterPoints));
        }
    }
};
}
#endif
'''
BEGIN = '''#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    Unwritten::Arrival::FArrivalAudit Arrival;
#endif
    Unwritten::Ground::FGroundProbe Probe;'''
# Preview version assignment happens after construction of the scope timer.
# The archive reader verifies only v3/v4 Glints or Storm configurations.
READY = "    ClearGenerated();\n    UProceduralMeshComponent* GroundMesh = Land;"
ACTIVATE = '''#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    if (Recipe.Version==3 || Recipe.Version==4) Arrival.Activate(Probe);
#endif'''
NORMAL = "    Normals.Init(FVector::UpVector,WaterP.Num());"
NORMAL_ARM = '''#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    Arrival.PrepareOcean(Normals,WaterP.Num(),FVector::UpVector);
#else
'''+NORMAL+'''
#endif'''
FINISH = '''    Populate(P);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    Arrival.AfterPopulate(P);
#endif'''


def replace(source, marker, version):
    if source.count(marker) != 1:
        raise ValueError("Missing or ambiguous island lifecycle marker")
    return source.replace(marker, version)


def check_engine(engine):
    for path, expected in ENGINE.items():
        data = (engine/path).read_text(encoding="utf-8-sig").encode()
        if sha256(data).hexdigest() != expected:
            raise ValueError("Recheck engine normal fallback and vector constants")


def read_sources(root):
    sources = {}
    for name, expected in PINS.items():
        raw = (root/name).read_text(encoding="utf8").encode()
        if sha1(b"blob %d\0" % len(raw)+raw).hexdigest() not in expected:
            raise ValueError("Review changed terrain and ocean lifetimes")
        sources[name] = raw.decode()
    return sources[ISLAND]


def change(original):
    marker = '#include "PhysicsEngine/BodySetup.h"\n'
    code = replace(original, marker, marker+"\n"+HELPER)
    code = replace(code, "    Unwritten::Ground::FGroundProbe Probe;", BEGIN)
    code = replace(code, READY, ACTIVATE+"\n"+READY)
    code = replace(code, NORMAL, NORMAL_ARM)
    return replace(code, "    Populate(P);", FINISH)


def generate(engine, root=ROOT):
    check_engine(engine)
    original = read_sources(root)
    code = change(original)
    name = ISLAND.as_posix()
    patch = "".join(difflib.unified_diff(original.splitlines(True), code.splitlines(True), "a/"+name, "b/"+name))
    header = (ROOT/HEADER).read_text(encoding="utf8")
    if (root/HEADER).exists():
        if (root/HEADER).read_text(encoding="utf8") != header:
            raise ValueError("Preserve edited scratch helper")
    else:
        patch += "".join(difflib.unified_diff([], header.splitlines(True), "/dev/null", "b/"+HEADER.as_posix()))
    return patch


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--engine", required=True, type=Path, help="Installed UE 5.9 Engine directory")
    cli.add_argument("--root", default=ROOT, type=Path, help="Core checkout containing the reviewed source")
    try:
        sys.stdout.buffer.write(generate(**vars(cli.parse_args())).encode())
    except (ValueError, OSError) as error:
        cli.error(str(error))
