"""Emit the two actual creek mesh loops for the portable replay. No source edits."""
import argparse
from pathlib import Path
import sys

from . import FlowPatch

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


def generate(root=FlowPatch.ROOT):
    old = (root / FlowPatch.FILE).read_text(encoding="utf-8")
    candidate = FlowPatch.transform(old, nodes=True)
    methods = []
    for name, source in (("Control", old), ("Candidate", candidate)):
        if source.count(START) != 1 or source.count(END) != 1:
            raise ValueError("Ambiguous geometry scope")
        body = source[source.index(START):source.index(END)]
        methods.append(SCOPE.replace("@NAME@", name) + body + FINISH)
    return "".join(methods)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--root", type=Path, default=FlowPatch.ROOT)
    try:
        sys.stdout.buffer.write(generate(cli.parse_args().root).encode("utf-8"))
    except (OSError, ValueError) as e:
        cli.error(str(e))
