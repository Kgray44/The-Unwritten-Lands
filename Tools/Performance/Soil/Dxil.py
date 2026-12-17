"""Check an offline DXC disassembly. Counts describe IR, never GPU cycles."""
import argparse
import json
from pathlib import Path
import re
import subprocess
import tempfile

from .FineBands import REVIEWED, faded
from .ShaderTrial import reconstruct, shader


def require(ok):
    if not ok:
        raise ValueError("Unexpected DXIL layout. Inspect the new compilation.")


def blocks(text):
    """Narrow reader for SDK dxcompiler 1.8's numeric block labels."""
    body, = re.findall(r"^define void @main\(\) \{\n(.*?)^\}", text, re.M | re.S)
    parts = re.split(r"^; <label>:(\d+)[^\n]*\n", body, flags=re.M)
    keys = ["0", *parts[1::2]]
    require(len(set(keys)) == len(keys))
    result = {}
    for key, lines in zip(keys, parts[::2]):
        ops = [s.split(";")[0].strip() for s in lines.splitlines() if s.split(";")[0].strip()]
        require(ops and ops[-1].startswith(("br i1 ", "br label ", "ret void")))
        require(not any(s.startswith(("br ", "ret ", "switch ")) or s.endswith(":") for s in ops[:-1]))
        result[key] = ops
    return result


def shifts(ops, bits):
    return sum(bool(re.search(r" = lshr i32 %\d+, " + str(bits) + "$", s)) for s in ops)


def edges(ops):
    return re.findall(r"label %(\d+)", ops[-1])


def bypass(ops):
    predicate, = re.findall(r"^br i1 %(\d+),", ops[-1])
    require(any(re.fullmatch("%" + predicate + r" = fcmp (?:fast )?oeq float %\d+, 0\.000000e\+00", s)
                for s in ops))
    yes, no = edges(ops)
    require(yes != no)
    return yes, no


def inspect(text, candidate, isolated):
    graph = blocks(text)
    start = graph["0"]
    summary = dict(ir_lines=sum(map(len, graph.values())),
                   conditional=sum(b[-1].startswith("br i1 ") for b in graph.values()))
    if not candidate:
        require(shifts(start, 15) == shifts(start, 16) == 12)
        if isolated:
            require(len(graph) == 1 and start[-1] == "ret void")
            summary["path_lines"] = {4: len(start)}
        return summary

    # In both wrappers the first two conditional branches must jump over
    # the 3rd and 4th triangle's three hashes to the *same* merge block.
    join, third = bypass(start)
    require(third in graph)
    join2, fourth = bypass(graph[third])
    require(fourth in graph and join == join2 and len({"0", join, third, fourth}) == 4)
    require(edges(graph[fourth]) == [join] and graph[fourth][-1].startswith("br label "))
    require(join in graph)
    for key, count in (("0", 6), (third, 3), (fourth, 3)):
        require(shifts(graph[key], 15) == shifts(graph[key], 16) == count)
    if isolated:
        require(len(graph) == 4 and graph[join][-1] == "ret void")
        short = len(start) + len(graph[join])
        mid = short + len(graph[third])
        summary["path_lines"] = {2: short, 3: mid, 4: mid + len(graph[fourth])}
    return summary


def compare(dxc, lineage):
    source = reconstruct(lineage)
    changed = faded(source, lineage)
    output = {}
    # No files or compiler output other than this private scratch input
    # and the in-memory disassembly. Run one bounded process at a time.
    with tempfile.TemporaryDirectory(prefix="fine-") as temp:
        path = Path(temp) / "soil.hlsl"
        for mode, code in (("stock", source), ("faded", changed)):
            output[mode] = {}
            for part in ("bands", "full"):
                isolated = part == "bands"
                path.write_text(shader(code, isolated), encoding="utf-8")
                proc = subprocess.run([str(dxc), "-T", "ps_6_6", "-E", "main", "-O3", "-HV", "2021",
                                       "-WX", str(path)], stdout=subprocess.PIPE, check=True,
                                      timeout=20, text=True)
                output[mode][part] = inspect(proc.stdout, mode == "faded", isolated)
    require(output["faded"]["full"]["conditional"] == output["stock"]["full"]["conditional"] + 2)
    return output


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--lineage", choices=REVIEWED, default="Loam")
    parser.add_argument("--dxc", type=Path, required=True)
    args = parser.parse_args()
    print(json.dumps(compare(args.dxc.resolve(strict=True), args.lineage), indent=2))
