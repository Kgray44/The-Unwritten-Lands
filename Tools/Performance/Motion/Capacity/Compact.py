"""Print an opt-in rain capacity diff or probe. Never write to the game."""
import argparse
import difflib
import sys
from pathlib import Path

from Tools.Performance.Motion.Trace import MotionPatch

FILE = "Rainfall.cpp"
INIT = "        int32 InitialQuads=2048;\n"
GROW = "        if (Written==RainVertices.Num())\n"
TRIAL = """#if UE_BUILD_DEVELOPMENT
    constexpr int32 CompactQuads=1536;
#endif
"""
SELECT = """#if UE_BUILD_DEVELOPMENT
        if (FParse::Param(FCommandLine::Get(),TEXT("RainCompact"))) InitialQuads=CompactQuads;
#endif
"""
PROMOTE = """#if UE_BUILD_DEVELOPMENT
        // The original still has transparent eye padding at quad 1536.
        // Grow one quad early to preserve that anchor in the section bounds.
        if (Written==(CompactQuads-1)*4 && RainVertices.Num()==CompactQuads*4)
        {
            RainVertices.SetNumUninitialized(2048*4);
            RainColors.SetNumUninitialized(2048*4);
        }
#endif
"""


def compact(body):
    anchor = "    if (Rain.IsEmpty())\n"
    for needle in (INIT, GROW, anchor):
        if body.count(needle) != 1 or "CompactQuads" in body:
            raise ValueError("Unexpected rain capacity path")
    return body.replace(anchor, TRIAL + anchor).replace(INIT, INIT + SELECT).replace(GROW, PROMOTE + GROW)


def generate(root=MotionPatch.ROOT, trace=False, probe=False, replay=False):
    diffs = []
    for name in ([FILE] if not trace or probe else MotionPatch.BLOBS):
        path = MotionPatch.SOURCE + name
        original = (root / path).read_text(encoding="utf-8")
        traced = MotionPatch.instrument(name, original)  # Verify the exact shared source blob.
        body = traced if trace else original
        if name == FILE:
            body = compact(body)
            if replay:
                # Compile the original growth block and the trial against the same stub arrays.
                def growth(source, first):
                    left = source.index(first)
                    return source[left:source.index("        for (int J=0;J<4;++J)", left)]
                return ("#pragma once\n" + TRIAL +
                        "template<bool Trial> void Append(int32 Written, Buffer& RainVertices, Buffer& RainColors)\n"
                        "{\n    if constexpr (Trial)\n    {\n" + growth(body, PROMOTE) +
                        "    }\n    else\n    {\n" + growth(original, GROW) + "    }\n}\n")
            if probe:
                return body
        diffs.extend(difflib.unified_diff(original.splitlines(True), body.splitlines(True),
                                          "a/" + path, "b/" + path))
    return "".join(diffs)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--root", type=Path, default=MotionPatch.ROOT)
    cli.add_argument("--trace", action="store_true", help="Include both MotionPatch files in the same diff")
    modes = cli.add_mutually_exclusive_group()
    modes.add_argument("--probe", action="store_true", help="Print the Rainfall.cpp candidate")
    modes.add_argument("--replay", action="store_true", help="Print the portable replay header")
    args = cli.parse_args()
    try:
        sys.stdout.buffer.write(generate(**vars(args)).encode("utf-8"))
    except (OSError, ValueError) as exc:
        cli.error(str(exc))
