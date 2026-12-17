"""Print a review-only root crossing proposal or stage a standalone comparison.

The trial consumes portable committed sources. It never edits the island,
launches an engine, or changes the game. Use a quiet window for timings.
"""
import argparse
import difflib
from hashlib import sha1
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from Tools.Performance.Meadow.MeadowPatch import once

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
SOURCE = "Source/UnwrittenLands/"
HEADER = SOURCE+"CoastRoots.h"
PINS = {HEADER: "fd9ee1d5e8201922a40a4b5fc85b1125eeb3f40a",
        SOURCE+"Meadow.cpp": "46df23f7aa2dd8be979d90793ce39babba798cf8",
        SOURCE+"CoastRill.h": "2dddd953f4511908e358226bc0423be4d3966a40",
        "Tests/Roots.cpp": "ef75e26ba82f20e742a00098f6eaf68d6f739ba7"}


def checked(name, raw):
    data = raw.replace(b"\r\n", b"\n")
    if len(raw) > 131072 or sha1(b"blob %d\0" % len(data)+data).hexdigest() != PINS[name]:
        raise ValueError("Review changed root or terrain input")
    return data.decode("utf8")


def sources(root):
    result = {}
    for name in PINS:
        with (root/name).open("rb") as f:
            result[name] = checked(name, f.read(131073))
    return result


GUARD = "#if defined(_MSC_VER) && !defined(__clang__) && defined(_M_FP_PRECISE) && !defined(__FAST_MATH__)"
FILTER = GUARD+"""
    // The root hull has |u|<=74 and |v|<=75. Bound every edge
    // on each family of parallel grid lines. Keep the original test for
    // refined grids and within 0.05 cm of any possible crossing.
    const bool Local=Pitch>=200. && Pitch<=800. && std::abs(Base.X)<=125000. && std::abs(Base.Y)<=125000. &&
        std::abs(Across.X)<=8. && std::abs(Across.Y)<=8. && std::abs(Along.X)<=8. && std::abs(Along.Y)<=8.;
    const auto Reaches=[&](double Centre,double U,double V)
    {
        const double Extent=74.*std::abs(U)+75.*std::abs(V)+.05;
        if (!Local || !(Extent<Pitch*.5)) return true;
        const double Nearest=std::floor(Centre/Pitch+.5)*Pitch;
        return !(std::abs(Centre-Nearest)>Extent);
    };
    const bool CheckX=Reaches(Base.X,Across.X,Along.X);
    const bool CheckY=Reaches(Base.Y,Across.Y,Along.Y);
    const bool Diagonal=Reaches(Base.X+Base.Y,Across.X+Across.Y,Along.X+Along.Y);
#endif
"""


def change(source):
    checked(HEADER, source.encode("utf8"))
    line = "    Vec A=Point(7);"
    source = once(source, line, FILTER+line)
    # Preserve the original calls literally for every unqualified compiler.
    calls = source[source.index("        Cross(A.X,B.X);"):source.index("        A=B;")]
    filtered = calls
    for call, flag in (("A.X,B.X", "CheckX"), ("A.Y,B.Y", "CheckY"), ("A.X+A.Y,B.X+B.Y", "Diagonal")):
        line = f"        Cross({call});"
        filtered = once(filtered, line, f"        if ({flag}) Cross({call});")
    source = once(source, calls, GUARD+"\n"+filtered+"#else\n"+calls+"#endif\n")
    line = "    const double Det=Across.X*Along.Y-Across.Y*Along.X;"
    return once(source, line, GUARD+"\n    if (!CheckX || !CheckY) return Gap;\n#endif\n"+line)


def patch(root=ROOT):
    before = sources(root)[HEADER]
    return "".join(difflib.unified_diff(before.splitlines(True), change(before).splitlines(True),
                                        "a/"+HEADER, "b/"+HEADER))


def build(folder, fp, *, count=True, stock_test=False, root=ROOT, comparison="guarded"):
    source = sources(root)
    old, new = source[HEADER], change(source[HEADER])
    if comparison != "guarded":
        if not count or stock_test or comparison not in ("control", "unguarded"):
            raise ValueError("Diagnostic comparisons are for replay only")
        new = old if comparison == "control" else new.replace(GUARD, "#if 1")
    file = HERE/"Check.cpp"
    if stock_test:
        dst = folder/HEADER
        dst.parent.mkdir(parents=True)
        dst.write_text(new, encoding="utf8")
        file = folder/"Tests/Roots.cpp"
        file.parent.mkdir()
        file.write_text(source["Tests/Roots.cpp"], encoding="utf8")
    else:
        for name, code in (("Stock", old), ("Sweep", new)):
            code = once(code, "namespace Coast", "namespace "+name)
            if count:
                line = "            const double Last=std::max(From,To);"
                code = once(code, line, "            ++Calls;\n"+line)
                if name == "Sweep" and comparison != "control":
                    line = "        const double Nearest="
                    code = once(code, line, "        ++Bounds;\n"+line)
            (folder/(name+".h")).write_text(code, encoding="utf8")
    args = ["cl.exe", "/nologo", "/std:c++20", "/O2", "/W4", "/WX", "/EHsc", "/permissive-",
            "/fp:"+fp, "/I.", "/FeRootSweep.exe"]
    if count and not stock_test:
        args.append("/DUL_ROOT_COUNT")
        if comparison == "unguarded" or (comparison == "guarded" and fp == "precise"):
            args.append("/DUL_ROOT_SWEEP")
    subprocess.run([*args, str(file)], cwd=folder, check=True, timeout=45,
                   env=dict(os.environ, TEMP=str(folder), TMP=str(folder)))
    return folder/"RootSweep.exe"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=("patch", "verify", "control", "unguarded", "native-test", "pairs"))
    parser.add_argument("--fp", choices=("precise", "fast"), default="precise")
    args = parser.parse_args()
    if args.mode == "patch":
        sys.stdout.buffer.write(patch().encode())
    else:
        local = ROOT/"Local"
        local.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=local) as tmp:
            out = Path(tmp).resolve()
            diagnostic = args.mode in ("control", "unguarded")
            exe = build(out, args.fp, count=diagnostic or args.mode == "verify",
                        stock_test=args.mode == "native-test", comparison=args.mode if diagnostic else "guarded")
            subprocess.run([str(exe)], cwd=out, check=True, timeout=60)
