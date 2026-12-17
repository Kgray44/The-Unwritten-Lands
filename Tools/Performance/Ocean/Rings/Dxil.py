"""Inspect standalone DXIL for the full Facets color calculation. No UE process or GPU."""
import argparse
import json
from pathlib import Path
import re
import subprocess
import tempfile

from .Rings import ARMS, stock, variant

PREAMBLE = """
cbuffer River {
    float ClockSeconds, TimeOffset, Runoff, Drift;
    float2 WindVelocity; float Turbulence, WhiteWater;
    float Relief, RainIntensity, DrySpecular, RainScatter;
    float WakeGain;
    float3 WakeA, WakeB, WakeC, WakeD;
};
struct Inputs { float3 CameraVector; float3x3 TangentToWorld; };
float3 surface(float3 PositionCm, float3 VertexData, float2 ChannelUV, Inputs Parameters,
               out float StormSpecular, out float3 SurfaceNormal, out float SurfaceRough, out float SurfaceOpacity)
{
"""
ENTRY = """
}
void main(float3 pos:TEXCOORD0, float3 vertex:TEXCOORD1, float2 uv:TEXCOORD2,
          float3 camera:TEXCOORD3, float3 normal:TEXCOORD4,
          out float4 color:SV_Target0, out float4 shading:SV_Target1, out float specular:SV_Target2)
{
    Inputs params = (Inputs)0;
    params.CameraVector = camera;
    params.TangentToWorld[2] = normal;
    float opacity, rough;
    float3 n;
    float3 c = surface(pos, vertex, uv, params, specular, n, rough, opacity);
    color = float4(c, opacity);
    shading = float4(n, rough);
}
"""


def compile_surface(dxc, source):
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory)/"river.hlsl"
        path.write_text(PREAMBLE+source+ENTRY, encoding="utf8")
        return subprocess.run([str(dxc), "-T", "ps_6_6", "-E", "main", "-O3", "-HV", "2021", "-WX", str(path)],
                              cwd=directory, check=True, text=True, stdout=subprocess.PIPE, timeout=15).stdout


def blocks(text):
    body, = re.findall(r"^define void @main\(\) \{\n(.*?)^\}", text, re.M | re.S)
    result = {"0": []}
    current = result["0"]
    for row in body.splitlines():
        if match := re.match(r"^; <label>:(\d+)", row):
            if match[1] in result:
                raise ValueError("Repeated label")
            current = result[match[1]] = []
        elif row.strip() and not row.startswith(";"):
            current.append(row.strip())
    return result


def routes(graph):
    """Bounded acyclic traversal. Count IR statements, including phis and branches."""
    pending = [("0", (), 0, 0, 0, 0)]
    paths, seen = [], set()
    while pending:
        label, chain, size, roots, shifts, wakes = pending.pop()
        if label in chain or not graph.get(label) or len(chain) > 64 or len(paths) >= 2048:
            raise ValueError("Review cyclic, missing or expanded control flow")
        ops = graph[label]
        seen.add(label)
        if any(re.match(r"(?:br|switch|ret) ", op) for op in ops[:-1]):
            raise ValueError("Unrecognized block separator")
        size += len(ops)
        roots += sum(" Sqrt(" in op for op in ops)
        shifts += sum("lshr i32" in op for op in ops)
        wakes += sum(" Exp(" in op for op in ops)
        jump = ops[-1]
        if jump == "ret void":
            paths.append((size, roots, shifts, wakes))
            continue
        if not re.fullmatch(r"br (?:i1 %\d+, label %\d+, |)label %\d+(?:, !dx.controlflow.hints !\d+)?", jump):
            raise ValueError("Unexpected jump")
        dests = re.findall(r"label %(\d+)", jump)
        for dest in dests:
            pending.append((dest, chain+(label,), size, roots, shifts, wakes))
    if not paths or seen != set(graph):
        raise ValueError("Incomplete traversal")
    return paths


def summarize(graph, arm):
    """Classify rain paths independently of four wake age/distance branches."""
    paths = routes(graph)
    expected = {"dry": 1, "3": 1}
    if arm in ("fixed", "age"):
        expected.update({"0": 1, "1": 3, "2": 3})
    elif arm != "control":
        raise ValueError("Unknown trial")
    counts, lengths = {}, {}
    # SDK 1.8.2502.11 leaves five common Sqrt operations. Each wake
    # contributes three Exp and one Sqrt. Each shaded ring adds one Sqrt.
    # Check independent hash shifts to catch a changed lowering.
    for size, roots, shifts, exps in paths:
        wakes, rem = divmod(exps, 3)
        layers = roots-5-wakes
        dry = shifts == 6
        key = "dry" if dry else str(layers)
        if (rem or wakes > 4 or key not in expected or (dry and layers != 0)
                or (not dry and shifts != 30+layers)):
            raise ValueError("Unreviewed wake or rain path")
        hist = counts.setdefault(key, [0]*5)
        hist[wakes] += 1
        if wakes == 0:
            lengths.setdefault(key, []).append(size)
    # Each wake has two bypass routes and one active route, (2+x)^4.
    if counts != {key: [factor*n for n in (16, 32, 24, 8, 1)] for key, factor in expected.items()}:
        raise ValueError("Incomplete rain or wake combinations")
    # The shortest inactive-wake path takes all four age bypasses.
    return dict(total_ir=sum(map(len, graph.values())), paths=len(paths),
                inactive_wakes={k: min(v) for k, v in sorted(lengths.items())})


def report(dxc):
    source = stock()[0]
    data = {arm: summarize(blocks(compile_surface(dxc, variant(source, arm))), arm) for arm in ARMS}
    ref = data["control"]["inactive_wakes"]
    for arm in ARMS[1:]:
        lengths = data[arm]["inactive_wakes"]
        if lengths["dry"] != ref["dry"] or lengths["0"] >= ref["3"]:
            raise ValueError("Review dry path or missing rain reduction")
        data[arm]["delta_ir"] = {k: v-ref["3"] for k, v in lengths.items() if k != "dry"}
    return data


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--dxc", required=True, type=Path)
    args = cli.parse_args()
    print(json.dumps(report(args.dxc.resolve()), indent=2))
