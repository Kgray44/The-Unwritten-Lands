"""Reconstruct the native custom expression from source, without importing unreal.

Print an offline pixel shader or a diff. Never create, load or save an asset.
Use from the project root, e.g. python -B -m Tools.Performance.Soil.ShaderTrial
"""
import argparse
import ast
import difflib
from pathlib import Path
import sys

from .FineBands import REVIEWED, faded


TOOLS = Path(__file__).resolve().parents[2]


def literal(module, name):
    tree = ast.parse((TOOLS / (module + ".py")).read_text(encoding="utf-8"))
    value, = (ast.literal_eval(s.value) for s in tree.body if isinstance(s, ast.Assign)
              and getattr(s.targets[0], "id", "") == name)
    return value


def reconstruct(lineage):
    if lineage not in REVIEWED or not __debug__:
        raise ValueError("Use a reviewed source tree with authoring assertions enabled")
    # Existing authoring modules refer to siblings by their unqualified names.
    sys.path.insert(0, str(TOOLS))
    try:
        import Afterwash
        import Alluvium
        import Loam
        import Riverbed
        import StrandSand
        import WildFloor

        meadow = literal("Meadow", "MEADOW")
        ground = meadow.split("SurfaceNormal =", 1)[0] + literal("GroundDetail", "DETAIL")
        rain = ground.replace("SurfaceNormal =", literal("RainGround", "WET") + "SurfaceNormal =")
        strand = StrandSand.transform(WildFloor.transform(rain))
        bed = Riverbed.riverbed(Afterwash.sand_code(strand))
        source = Loam.loam(Alluvium.sorted_bed(bed))
        if lineage == "StreamDeposits":
            import StreamDeposits
            source = StreamDeposits.deposits(source)
        return source
    finally:
        sys.path.pop(0)


HEADER = """
cbuffer Settings {
    float SeaLevelCm, ClockSeconds, TimeOffset, DetailStrength;
    float GrainContrast, GrainRelief, LooseCover, DryRoughness;
    float GroundWetness, WetGloss, WetDarkening, WashGain;
    float FilmSheen, SoilExposure, SandBlend, SandPebbles;
    float SandRippleRelief, RunupCm, WetEdgeBlendCm, WetEdgeBreakupCm;
    float SlateContrast, GravelCover, LoamRelief, SedimentVariety;
    float3 GroundTint, SandMineralTint;
};
void main(float3 PositionCm:TEXCOORD0, float4 VertexData:COLOR0, float2 BankUV:TEXCOORD1,
          out float4 A:SV_Target0, out float4 B:SV_Target1)
{
float SandPotential = VertexData.a;
float3 SurfaceNormal;
float SurfaceRough;
"""


def shader(code, isolated=False):
    if isolated:
        # Keep all band outputs live, even when gravel and sand are absent.
        core, _ = code.split("// The island supplies", 1)
        tilt = "bedTilt" if "float2 bedTilt =" in core else "float2(0.,0.)"
        return (HEADER.replace("out float4 B:SV_Target1", "out float4 B:SV_Target1, out float2 C:SV_Target2")
                + core + "A = field; B = float4(slope,loamDelta); C = " + tilt + ";\n}\n")
    before, expression = code.split("return saturate(base * GroundTint.rgb * shade);")
    if expression.strip():
        raise ValueError("Unexpected output")
    return (HEADER + before + "A = float4(saturate(base * GroundTint.rgb * shade), SurfaceRough);\n"
            "B = float4(SurfaceNormal,1.);\n}\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--lineage", choices=REVIEWED, default="Loam")
    parser.add_argument("--emit", choices=("patch", "stock", "faded"), default="patch")
    parser.add_argument("--isolated", action="store_true")
    args = parser.parse_args()
    original = reconstruct(args.lineage)
    candidate = faded(original, args.lineage)
    if args.emit == "patch":
        print("".join(difflib.unified_diff(original.splitlines(True), candidate.splitlines(True),
                                           args.lineage, args.lineage + "Faded")), end="")
    else:
        print(shader(original if args.emit == "stock" else candidate, args.isolated), end="")
