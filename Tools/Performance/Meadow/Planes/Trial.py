"""Pinned print-only trial for Core's 058 projection, with an isolated MSVC replay."""
import argparse
import difflib
import hashlib
from pathlib import Path
from statistics import median
import subprocess
import sys
import tempfile


HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
HEADER = "Source/UnwrittenLands/StoneClearance.h"
TEST = "Tools/TestStoneClearance.cpp"
PINS = {HEADER: "80184951d10121ed22b4e1a191e811cd332ef003",
        TEST: "457ddd4ce6e9b8ee07c295245daff4f5f782ddbd"}
ORIGINAL = """        for (int I=0;I<(Bank ? 8 : Directions);++I)
            Limits[I]=std::max(Limits[I],X[I]*A+Y[I]*B);
"""
CANDIDATE = """        // Keep the projection loops fixed-size. Banks only use the first octagon.
        for (int I=0;I<8;++I)
            Limits[I]=std::max(Limits[I],X[I]*A+Y[I]*B);
        if (Bank) return;
        for (int I=8;I<Directions;++I)
            Limits[I]=std::max(Limits[I],X[I]*A+Y[I]*B);
"""


def checked(root, path):
    with (root / path).open("rb") as stream:
        data = stream.read(65537)
    if len(data) > 65536:
        raise ValueError("Oversize trial input")
    data = data.replace(b"\r\n", b"\n")
    if hashlib.sha1(b"blob %d\0" % len(data) + data).hexdigest() != PINS[path]:
        raise ValueError("Review changed " + path)
    return data.decode("utf-8")


def change(old):
    if old.count(ORIGINAL) != 1:
        raise ValueError("Ambiguous projection")
    return old.replace(ORIGINAL, CANDIDATE)


def patch(root):
    old = checked(root, HEADER)
    return "".join(difflib.unified_diff(old.splitlines(True), change(old).splitlines(True),
                                        "a/" + HEADER, "b/" + HEADER))


def build(work, root):
    old = checked(root, HEADER)
    test = checked(root, TEST)
    for label, text in (("Stock", old), ("Trial", change(old))):
        (work / (label + ".h")).write_text(text.replace("namespace Coast", "namespace " + label),
                                            encoding="utf-8")
        # Execute the same native assertions on each independent type.
        source = test.replace('#include "../' + HEADER + '"', '#include "' + label + '.h"')
        source = source.replace("using Coast::StoneOutline;", "using " + label + "::StoneOutline;")
        source = source.replace("int main()", "void Test" + label + "()")
        (work / (label + "Test.cpp")).write_text(source, encoding="utf-8")
    subprocess.run(["cl.exe", "/nologo", "/std:c++20", "/O2", "/W4", "/WX", "/EHsc", "/permissive-",
                    "/fp:precise", "/I.", "/FePlanes.exe", str(HERE / "Planes.cpp"),
                    "StockTest.cpp", "TrialTest.cpp"], cwd=work, check=True, timeout=45)
    return work / "Planes.exe"


def summary(data):
    cases = data.split("case ")
    if len(cases) != 4 or cases[0]:
        raise ValueError("Expected three workloads")
    for case in cases[1:]:
        title, *samples = case.strip().splitlines()
        if [s.split()[:2] for s in samples] != [["pair", str(i)] for i in range(12)]:
            raise ValueError("Expected 12 ordered pairs")
        rows = [list(map(float, s.split()[2:])) for s in samples]
        if not all(len(row) == 2 and all(0 < x < 10000 for x in row) for row in rows):
            raise ValueError("Invalid duration")
        stock, trial = zip(*rows)
        differences = [a-b for a, b in rows]
        yield (title, median(stock), median(trial), median(differences),
               median(100*(x-y)/x for x, y in rows), min(differences), max(differences),
               sum(d > 0. for d in differences))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT)
    action = parser.add_mutually_exclusive_group(required=True)
    action.add_argument("--patch", action="store_true")
    action.add_argument("--verify", action="store_true")
    action.add_argument("--pairs", action="store_true")
    args = parser.parse_args()
    if args.patch:
        sys.stdout.buffer.write(patch(args.root).encode("utf-8"))
    else:
        local = ROOT / "Local"
        local.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=local) as directory:
            exe = build(Path(directory), args.root)
            result = subprocess.run([str(exe), "--pairs" if args.pairs else "--verify"], cwd=directory,
                                    check=True, timeout=30, text=True, stdout=subprocess.PIPE)
            print(result.stdout, end="")
            if args.pairs:
                for title, a, b, change_ms, pct, lo, hi, wins in summary(result.stdout):
                    print(f"{title} median {a:.6f} -> {b:.6f} ms, paired saving {change_ms:.6f} ms "
                          f"({pct:.2f}%), range [{lo:.6f}, {hi:.6f}] ms, {wins}/12 wins")
