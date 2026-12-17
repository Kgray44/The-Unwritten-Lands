"""Inspect SDK DXC IR for standalone shader functions. No rendering or engine launch."""
import argparse
import json
from pathlib import Path
import re
import subprocess
import tempfile

from .Source import stock
from .Sprays import ARMS, candidate

SURFACE = """
cbuffer Controls { float3 Tint; float SprayWidth; float NeedleDensity; float NeedleTransmission; float BarkContrast; };
float3 surface(float2 SprayUV, float3 RestCm, float Variation, float3 Palette,
               out float CanopyCoverage, out float3 BackScatter, out float3 FiberNormal)
{
"""
ENTRY = """
}
void main(float2 uv:TEXCOORD0, float3 rest:TEXCOORD1, float variation:TEXCOORD2, float3 palette:TEXCOORD3,
          out float4 color:SV_Target0, out float3 normal:SV_Target1, out float3 transmission:SV_Target2)
{
    float coverage;
    float3 rgb = surface(uv, rest, variation, palette, coverage, transmission, normal);
    color = float4(rgb, coverage);
}
"""
MASK = """
}
void main(float2 uv:TEXCOORD0, float3 rest:TEXCOORD1, float variation:TEXCOORD2, float3 palette:TEXCOORD3)
{
    float coverage;
    float3 normal, transmission;
    surface(uv, rest, variation, palette, coverage, transmission, normal);
    clip(coverage-.5);
}
"""
VERTEX = """
struct FDFMatrix { float4x4 M; float3 PostTranslation; };
cbuffer Frame {
    FDFMatrix Transform; float3 EyeCm;
    float2 WindVelocity; float PlantSeed; float ClockSeconds; float TimeOffset;
    float GustStrength; float BendCm; float BoughCm; float CrownCm; float Flutter;
};
FDFMatrix GetInstanceToWorldDF(uint Parameters) { return Transform; }
float3 motion(float3 LocalCm, float Flex, uint Parameters)
{
"""
END_VERTEX = """
}
float4 main(float3 local:POSITION, float flex:TEXCOORD0):SV_Position
{
    return float4(motion(local,flex,0),1.);
}
"""


def shader(source, part):
    surface, wind = source
    if part == "wind":
        return "vs_6_6", VERTEX+wind+END_VERTEX
    return "ps_6_6", SURFACE+surface+{"surface": ENTRY, "mask": MASK}[part]


def compile_text(dxc, source, part, folder):
    target, contents = shader(source, part)
    path = folder/"canopy.hlsl"
    path.write_text(contents, encoding="utf8")
    return subprocess.run([str(dxc), "-T", target, "-E", "main", "-O3", "-HV", "2021", "-WX", str(path)],
                          stdout=subprocess.PIPE, check=True, timeout=20, text=True).stdout


def blocks(text):
    body, = re.findall(r"^define void @main\(\) \{\n(.*?)^\}", text, re.M | re.S)
    groups = re.split(r"^; <label>:(\d+)[^\n]*\n", body, flags=re.M)
    result = {}
    for key, lines in zip(["0", *groups[1::2]], groups[::2]):
        ops = [line.split(";")[0].strip() for line in lines.splitlines()]
        ops = [line for line in ops if line]
        if (key in result or not ops or not ops[-1].startswith(("br ", "ret void"))
                or any(op.startswith(("br ", "ret ", "switch ")) or op.endswith(":") for op in ops[:-1])):
            raise ValueError("Unsupported DXIL block layout")
        result[key] = ops
    return result


def paths(graph, part, arm):
    """Trace the palette and exact-zero branches, rejecting changed layouts."""
    faded = set()
    if part == "wind":
        if arm in ("wind", "both"):
            faded.add("motion")
    elif part in ("surface", "mask"):
        if arm in ("spray", "surface", "both"):
            faded.add("needle")
        if part == "surface" and arm in ("bark", "surface", "both"):
            faded.add("bark")
    else:
        raise ValueError("Unexpected shader")
    seen, results = set(), {}
    pending = [("0", "motion" if part == "wind" else None, None, ())]
    while pending:
        label, material, state, chain = pending.pop()
        if label not in graph or label in chain:
            raise ValueError("Missing or cyclic shader block")
        seen.add(label)
        chain = chain+(label,)
        block = graph[label]
        if block[-1] == "ret void":
            if not material or (state is not None) != (material in faded):
                raise ValueError("Unexpected path to return")
            key = material+"_"+(state or "full")
            if key in results:
                raise ValueError("Ambiguous path")
            ops = [op for tag in chain for op in graph[tag]]
            results[key] = dict(lines=len(ops), shifts=sum("lshr i32" in op for op in ops))
            continue
        jump = re.fullmatch(r"br label %(\d+)", block[-1])
        if jump:
            pending.append((jump[1], material, state, chain))
            continue
        fork = re.fullmatch(r"br i1 %(\d+), label %(\d+), label %(\d+), !dx.controlflow.hints !\d+", block[-1])
        if not fork or state or fork[2] == fork[3]:
            raise ValueError("Unreviewed shader control flow")
        test, = [op for op in block if op.startswith("%"+fork[1]+" = ")]
        if not material:
            if label != "0" or not re.fullmatch(r"%\d+ = fcmp fast ogt float %4, %3", test):
                raise ValueError("Unexpected palette predicate")
            for channel in (0, 1):
                op = f"%{channel+3} = call float @dx.op.loadInput.f32(i32 4, i32 3, i32 0, i8 {channel}, i32 undef)"
                if op not in block:
                    raise ValueError("Palette input moved")
            pending.extend([(fork[2], "needle", None, chain), (fork[3], "bark", None, chain)])
        elif material in faded and re.fullmatch(r"%\d+ = fcmp fast oeq float %\d+, 0\.000000e\+00", test):
            pending.extend([(fork[2], material, "faded", chain), (fork[3], material, "full", chain)])
        else:
            raise ValueError("Unexpected fade predicate")
    expected = {"motion_full"} if part == "wind" else {"needle_full", "bark_full"}
    if seen != set(graph) or set(results) != expected | {v+"_faded" for v in faded}:
        raise ValueError("Incomplete graph")
    return results


def report(dxc):
    result, cache = {}, {}
    source = stock()
    with tempfile.TemporaryDirectory() as directory:
        for arm in ARMS:
            variant = candidate(*source, arm)
            result[arm] = {}
            for part in ("surface", "mask", "wind"):
                key = shader(variant, part)
                if key not in cache:
                    cache[key] = blocks(compile_text(dxc, variant, part, Path(directory)))
                graph = cache[key]
                routes = paths(graph, part, arm)
                result[arm][part] = dict(lines=sum(map(len, graph.values())), paths=routes)
                for route, row in routes.items():
                    base = result["control"][part]["paths"][route.replace("_faded", "_full")]
                    row["delta"] = row["lines"]-base["lines"]
                    row["percent"] = round(100*row["delta"]/base["lines"], 2)
                    if row["shifts"] != (0 if route.endswith("_faded") else base["shifts"]):
                        raise ValueError("Unexpected number of hash shifts")
                    if route.endswith("_faded") and row["delta"] >= 0:
                        raise ValueError("Faded path did not shrink")
    if not all(result["control"][k]["paths"][route]["shifts"]
               for k, route in (("wind", "motion_full"), ("surface", "bark_full"))):
        raise ValueError("Missing reference hash shifts")
    return result


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--dxc", type=Path, required=True, help="Windows SDK x64 dxc.exe")
    cfg = cli.parse_args()
    print(json.dumps(report(cfg.dxc), indent=2, sort_keys=True))
