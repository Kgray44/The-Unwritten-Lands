"""Emit the two actual creek mesh loops for the portable replay. No source edits."""
import argparse
from pathlib import Path
import subprocess
import sys

from . import FlowPatch

CONTROL = "10c40719c39c91f851951c7f380f94e33bfdbaf3"
CORE = "3ff46753f1df69c40dd4c4bdb8648bf02a8fd3d5"

# Extract both loops. Container, math, generated-world and material query
# stand-ins are local to the C++ replay. Stop before making the component.
START = "    Bed=Terrain;\n"
END = "        auto* Flow=NewObject<UProceduralMeshComponent>"
SCOPE = """    void @NAME@(const Coast::Field& Field, const Coast::Rill& Course, const TArray<FVector>& Terrain,
              bool Render, bool Tidal)
    {
    const double CreekPitch=Course.Pitch*100.;
    const auto Z=[&](int K){return Terrain[K].Z;};
"""
FINISH = """    }
    Finds=Index.Finds;
    Inserts=int(Index.Values.size());
    StitchLookups=Index.Checked;
    ReverseCount=Reverse;
    Positions=std::move(P);
    FlowNormals=std::move(N);
    UV0=std::move(WaterUV);
    Tint=std::move(Color);
    FlowTangents=std::move(Tangent);
    Faces=std::move(Tri);
    }
"""


def scope(source, begin, end):
    if source.count(begin) != 1 or source.count(end) != 1 or source.index(begin) >= source.index(end):
        raise ValueError("Ambiguous geometry scope")
    return source[source.index(begin):source.index(end)]


def from_git(root, revision, file):
    # Fixed commits, never the live editor checkout. Require complete local history.
    path = f"{revision}:Source/UnwrittenLands/{file}"
    result = subprocess.run(["git", "--no-lazy-fetch", "cat-file", "blob", path],
                            cwd=root, capture_output=True, check=False)
    if result.returncode:
        raise ValueError(f"Missing local source for {revision}")
    return result.stdout.decode("utf-8").replace("\r\n", "\n")


def core_pair(root):
    header = from_git(root, CORE, "CoastRill.h")
    helper = scope(header, "// Reuse a (d+1)^2", "// The subdivision divides")
    original = from_git(root, CONTROL, "CoastRill.h")
    local = (root / FlowPatch.FILE).with_name("CoastRill.h").read_text(encoding="utf-8")
    if original != local or header.replace(helper, "") != original:
        raise ValueError("Unexpected change outside the patch helper")
    shingle = (root / FlowPatch.FILE).with_name("CoastShingle.h").read_text(encoding="utf-8")
    if not shingle == from_git(root, CONTROL, "CoastShingle.h") == from_git(root, CORE, "CoastShingle.h"):
        raise ValueError("Compare matching shingle generators")
    return (from_git(root, CONTROL, "Creek.cpp"), from_git(root, CORE, "Creek.cpp"),
            "namespace Coast {\n" + helper + "}\n")


def generate(root=FlowPatch.ROOT, core=False):
    if core:
        old, candidate, helper = core_pair(root)
    else:
        old = (root / FlowPatch.FILE).read_text(encoding="utf-8")
        candidate = FlowPatch.transform(old, nodes=True)
        helper = ""
    floor = ("    if (CreekPitch<=0. ||", "    if (!Stream ||")
    stones = ("        Coast::ScatterShingle(", "        if (!Pebbles.IsEmpty())")
    for bounds in (floor, stones):
        if scope(old, *bounds) != scope(candidate, *bounds):
            raise ValueError("Review the shingle fit before comparing")
    # BedAt is called with no Stream for every stone. Keep the actual early
    # return and interpolation, stopping before any weather or wave work.
    fit = """    bool Fit(const FVector& P,double CreekPitch,double& Height,FVector* FloorNormal)
    {
""" + scope(old, *floor) + """    return true;
    }
"""
    methods = []
    for name, source in (("Control", old), ("Candidate", candidate)):
        body = scope(source, START, END)
        methods.append(SCOPE.replace("@NAME@", name) + body + FINISH)
    return ("#ifdef CHANNEL_DECLARATIONS\n" + helper + "#else\n" +
            f"    static constexpr bool IsCore={str(core).lower()};\n" +
            fit + "".join(methods) + "#endif\n")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--root", type=Path, default=FlowPatch.ROOT)
    cli.add_argument("--core", action="store_true", help="Compare 040 directly with Core's 3ff4675")
    try:
        sys.stdout.buffer.write(generate(**vars(cli.parse_args())).encode("utf-8"))
    except (OSError, ValueError) as e:
        cli.error(str(e))
