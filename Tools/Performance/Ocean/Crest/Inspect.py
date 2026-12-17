"""Inspect complete WPO expressions in a standalone DXC vertex wrapper."""
import argparse
import json
from pathlib import Path
import re
import subprocess
import tempfile

from . import Crest

PREAMBLE = """
cbuffer Inputs {
    float ClockSeconds, TimeOffset, Runoff, SwashReach;
    float SwellGain, Choppiness;
    float4 RiverMouth, RiverJet;
};
float3 Displace(float3 PositionCm, float3 VertexData, float2 BeachUV) {
"""
ENTRY = """
}
float4 main(float3 pos:POSITION, float3 data:TEXCOORD0, float2 beach:TEXCOORD1):SV_Position {
    return float4(pos+Displace(pos,data,beach),1.);
}
"""


def compile_graph(dxc, expression):
    with tempfile.TemporaryDirectory() as temp:
        file = Path(temp)/"water.hlsl"
        file.write_text(PREAMBLE+expression+ENTRY, encoding="utf-8")
        return subprocess.run([str(dxc.resolve()), "-T", "vs_6_6", "-E", "main", "-HV", "2021",
                               "-O3", "-WX", str(file)], check=True, text=True, timeout=15,
                              stdout=subprocess.PIPE, cwd=temp).stdout


def routes(text):
    body, = re.findall(r"^define void @main\(\) \{\n(.*?)^\}", text, re.M | re.S)
    graph = {"0": []}
    block = graph["0"]
    for line in body.splitlines():
        if label := re.match(r"^; <label>:(\d+)", line):
            if label[1] in graph:
                raise ValueError("Duplicate label")
            block = graph[label[1]] = []
        elif line.strip() and not line.startswith(";"):
            block.append(line.strip())
    pending = [("0", (), 0, 0)]
    seen, paths = set(), []
    while pending:
        label, trace, count, sine = pending.pop()
        if label in trace or not graph.get(label) or len(trace) >= 64 or len(paths) >= 128:
            raise ValueError("Review unexpected vertex control flow")
        seen.add(label)
        ops = graph[label]
        if any(op.startswith(("ret ", "br ", "switch ")) for op in ops[:-1]):
            raise ValueError("Unexpected block terminator")
        count += len(ops)
        sine += sum(" Sin(" in op for op in ops)
        if ops[-1] == "ret void":
            paths.append((sine, count))
        elif re.fullmatch(r"br (?:i1 %\d+, label %\d+, |)label %\d+(?:, !dx.controlflow.hints !\d+)?", ops[-1]):
            for target in re.findall(r"label %(\d+)", ops[-1]):
                pending.append((target, trace+(label,), count, sine))
        else:
            raise ValueError("Unexpected jump")
    if seen != set(graph) or not paths:
        raise ValueError("Incomplete path coverage")
    return sorted(paths)


def compare(dxc, path, name):
    code = Crest.read_graph(path, name)
    return {arm: routes(compile_graph(dxc, Crest.variant(code, arm))) for arm in Crest.ARMS}


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("dxc", type=Path)
    cli.add_argument("name", choices=Crest.GRAPHS)
    cli.add_argument("package", type=Path)
    args = cli.parse_args()
    print(json.dumps(compare(args.dxc, args.package, args.name)))
