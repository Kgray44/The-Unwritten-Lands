"""Print a Core-only trial diff or replay its density decision outside Unreal."""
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
SOURCE = Path("Source/UnwrittenLands")
HEADERS = {
    "Habitat.h": "1695e761ab1e24ca6566bf8a134ebcc1907c6196",
    "CoastField.h": "cf2f2683e4d76e68421bdfd88f98582a8a005790",
    "CoastLandform.h": "fd46b732604d1348fdbd5c9142e79f29edf84a59",
}
MEADOW = {
    "c92d69414af6ea7e766722dcd73d644f73cda22c": "f4b89da20054ab84d7d8f51af53dba753967f160",
    "93780f908bce88c9e6a29c9d29a78509e6c61875": "80184951d10121ed22b4e1a191e811cd332ef003",
}
HABITAT = "            const auto Habitat=Coast::HabitatAt(Field,X,Y,Z*.01,Grade);\n"
CHANCE = """            // The same soil pocket can continue across several cells.
            // Leave breaks around the stone rather than tracing its outline.
            const double Pocket=Part ? Coast::Ramp(-.48,.38,Field.Noise(X,Y,1.25,413)) : 1.;
            const double PatchChance=Part ? (.12+.66*Pocket)*(1.-.63*Coast::Ramp(24.,70.,Gap)) : .52;
"""
DECIDE = "            if (Rand(2)>=GrassCover*PatchChance*Habitat.Cover*Coast::PathCover(X,Y)) continue;\n"
SIZE = """            const double Width=Part ? FMath::Clamp((Gap-3.)*(.005+.00148*Rand(3)),.10,.56) : .84+.62*Rand(3);
            const double Breadth=Part ? FMath::Max(.26+.17*Rand(6),Width*1.65) : Width*(.78+.4*Rand(6));
            const double Height=Habitat.Height*(Part ? .31+.32*Rand(4)+.18*Pocket : .74+.52*Rand(4));
"""
GATE = """            // Habitat.h caps cover at .36+.37+.29, with PathCover <= 1.
            // Retain a rounding margin. Recheck this bound if habitat changes.
            const double DensityRoll=Rand(2);
            if (TryChance && DensityRoll>=GrassCover*PatchChance*1.021) continue;
"""
ORIGINAL = HABITAT + CHANCE + DECIDE + SIZE
CANDIDATE = CHANCE + GATE + HABITAT + DECIDE.replace("Rand(2)", "DensityRoll") + SIZE
ANCHOR = "    const double Start=AuditFit ? FPlatformTime::Seconds() : 0.;\n"
SELECT = """#if !UE_BUILD_SHIPPING
    static const bool ChanceFlag=FParse::Param(FCommandLine::Get(),TEXT("MeadowChance"));
    const bool TryChance=ChanceFlag && GetNetMode()==NM_Standalone;
#else
    constexpr bool TryChance=false;
#endif
"""


def bounded(path):
    with path.open("rb") as stream:
        raw = stream.read(128 * 1024 + 1)
    if len(raw) > 128 * 1024:
        raise ValueError("Unexpected source length")
    data = raw.replace(b"\r\n", b"\n")
    return data.decode("utf-8"), hashlib.sha1(b"blob %d\0" % len(data) + data).hexdigest()


def checked(path, expected):
    text, digest = bounded(path)
    if digest != expected:
        raise ValueError("Review changed input " + path.name)
    return text


def meadow(root):
    text, digest = bounded(root / SOURCE / "Meadow.cpp")
    if digest not in MEADOW:
        raise ValueError("Review changed placement")
    checked(root / SOURCE / "StoneClearance.h", MEADOW[digest])
    return text


def inputs(root):
    return {name: checked(root / SOURCE / name, pin) for name, pin in HEADERS.items()}


def change(old):
    if old.count(ANCHOR) != 1 or old.count(ORIGINAL) != 1:
        raise ValueError("Review changed placement")
    return old.replace(ANCHOR, ANCHOR + SELECT).replace(ORIGINAL, CANDIDATE)


def patch(root):
    inputs(root)
    path = (SOURCE / "Meadow.cpp").as_posix()
    old = meadow(root)
    return "".join(difflib.unified_diff(old.splitlines(True), change(old).splitlines(True),
                                        "a/" + path, "b/" + path))


def fragment(text):
    # Counters compile out of the timed instantiations.
    return text.replace("FMath::Max", "std::max").replace("FMath::Clamp", "std::clamp").replace(
        HABITAT, "            if constexpr (Count) ++Calls;\n" + HABITAT)


def build(work, root):
    change(meadow(root))
    for name, data in inputs(root).items():
        (work / name).write_text(data, encoding="utf-8")
    (work / "Reference.inl").write_text(fragment(ORIGINAL), encoding="utf-8")
    (work / "Trial.inl").write_text(fragment(CANDIDATE), encoding="utf-8")
    subprocess.run(["cl.exe", "/nologo", "/std:c++20", "/O2", "/W4", "/WX", "/EHsc", "/permissive-",
                    "/fp:precise", "/I.", "/FoChance.obj", "/FeChance.exe", str(HERE / "Chance.cpp")],
                   cwd=work, check=True, timeout=45)
    return work / "Chance.exe"


def summarize(data):
    cases = data.split("case ")
    if len(cases) != 6:
        raise ValueError("Expected five density cases")
    for case in cases[1:]:
        label, *pairs = case.strip().splitlines()
        if [line.split()[:2] for line in pairs] != [["pair", str(i)] for i in range(12)]:
            raise ValueError("Expected twelve alternating pairs")
        rows = [list(map(float, line.split()[2:])) for line in pairs]
        if any(len(row) != 2 or not all(0 < x < 10000 for x in row) for row in rows):
            raise ValueError("Invalid sample")
        a, b = zip(*rows)
        savings = [x-y for x, y in rows]
        print(label)
        print(f"median {median(a):.6f} -> {median(b):.6f} ms, "
              f"paired saving {median(savings):.6f} ms "
              f"({median(100*(x-y)/x for x, y in rows):.2f}%), "
              f"range [{min(savings):.6f}, {max(savings):.6f}] ms, "
              f"{sum(x > 0 for x in savings)}/12 wins")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--patch", action="store_true")
    mode.add_argument("--verify", action="store_true")
    mode.add_argument("--pairs", action="store_true")
    args = parser.parse_args()
    if args.patch:
        sys.stdout.buffer.write(patch(args.root).encode("utf-8"))
    else:
        local = ROOT / "Local"
        local.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=local) as directory:
            exe = build(Path(directory), args.root)
            result = subprocess.run([str(exe), "--pairs" if args.pairs else "--verify"],
                                    cwd=directory, timeout=45, check=True, text=True, stdout=subprocess.PIPE)
            print(result.stdout, end="")
            if args.pairs:
                summarize(result.stdout)
