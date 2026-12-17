"""Emit a Core review diff or a second copy of just Rill for the C++ comparison."""
import argparse
import difflib
import hashlib
from pathlib import Path
import sys


def proposal(old, projection_only=False):
    if hashlib.sha256(old.encode()).hexdigest() != "67e37d21c8879b668d996865fe19b26a6b99d840df7df11ba0655c5fe601e78f":
        raise ValueError("Unexpected Rill implementation. Recheck ranges and interpolation before use.")
    start = old.index("        for (int i=first;")
    interpolation = old.index("            stage=Mix(", start)
    last = old.index("            v.Along=", interpolation)
    resume = old.index("        // Vary the wetted perimeter", last)
    # Keep tie order, projection math, signed cross-coordinate and Along.
    # Only the final winner contributes to the bed and flow equations.
    new = (old[:start] + """        int winner=0;
        double alongSegment=0.;
""" + old[start:interpolation] + """            winner=i;
            alongSegment=t;
""" + old[last:resume] + """        // Only the closest segment contributes to bed shape and flow.
        {
            const int i=winner;
            const auto& a=Path[i-1];
            const auto& b=Path[i];
            const double length=b.Along-a.Along,t=alongSegment;
""" + old[interpolation:last] + "        }\n" + old[resume:])
    if projection_only:
        return new
    # Keep the exact negative depth. The dry side can contribute to
    # interpolated water depth, even if its own gravel and wetness are zero.
    new = new.replace("        const double bank=std::max(0.,dist-half);\n", "")
    new = new.replace("        const double level=std::min(stage,floor-.035);\n", "")
    new = new.replace("std::min({3.69,bar+", "std::min({MaxBlend,bar+")
    return new.replace("        const double edge=dist/half;", """        const double bank=std::max(0.,dist-half);
        const double level=std::min(stage,floor-.035);
        // Beyond the maximum blend width, both bank masks have already
        // reached zero (bar <= 3). The uncut floor still sets dry depth.
        constexpr double MaxBlend=3.69;
        if (bank>=MaxBlend)
        {
            v.Depth=-std::clamp(floor-level,.001,.13);
            return v;
        }
        const double edge=dist/half;""")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--replay", action="store_true")
    parser.add_argument("--projection-only", action="store_true")
    args = parser.parse_args()
    file = "Source/UnwrittenLands/CoastRill.h"
    original = (Path(__file__).resolve().parents[3] / file).read_text(encoding="utf-8")
    candidate = proposal(original, args.projection_only)
    if args.replay:
        body = candidate[candidate.index("struct Rill\n"):candidate.index("// Barycentric")]
        # Count work in a separate, untimed copy. Compare its outputs too.
        counted = body.replace("struct Rill\n{", """struct CountedRill
{
    mutable unsigned Original=0, Deferred=0, Outer=0;""")
        counted = counted.replace("winner=i;", "++Original; winner=i;")
        counted = counted.replace("const int i=winner;", "++Deferred; const int i=winner;")
        counted = counted.replace("v.Depth=-std::clamp(floor-level", "++Outer; v.Depth=-std::clamp(floor-level")
        text = "namespace Coast\n{\n" + body.replace("struct Rill\n", "struct DeferredRill\n") + counted + "}\n"
    else:
        text = "".join(difflib.unified_diff(original.splitlines(True), candidate.splitlines(True),
                                            "a/" + file, "b/" + file))
    sys.stdout.buffer.write(text.encode("utf-8"))
