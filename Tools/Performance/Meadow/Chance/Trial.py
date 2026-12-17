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
LEGACY_HEADERS = {
    "Habitat.h": "1695e761ab1e24ca6566bf8a134ebcc1907c6196",
    "CoastField.h": "cf2f2683e4d76e68421bdfd88f98582a8a005790",
    "CoastLandform.h": "fd46b732604d1348fdbd5c9142e79f29edf84a59",
}
HEADERS = {
    "Habitat.h": LEGACY_HEADERS["Habitat.h"],
    "CoastField.h": "ab0bdb421d0ce9b1d87d5411b331baf07124edab",
    "CoastLandform.h": "a43d6023f3a1096b2969966ee4eab63303b5619a",
}
# The same Meadow.cpp appears with two terrain revisions. Keep each
# coastline together. Accepting each file independently permits mixtures.
SMOOTH_BED = {
    "CoastField.h": "ac39a494f0f4ae02c092afc38eee2dfae13b1425",
    "CoastLandform.h": "335c4d9ebf0bf926e7039416112d41ef11b7b6b7",
    "CoastRill.h": "4e02c11e028b08d04d986d51e4d902bf3642ff63",
}
SEATED = "46df23f7aa2dd8be979d90793ce39babba798cf8"
# Match the complete placement source to one header set and the exact
# transformed source. 073 keeps the v5 height branch. Its fine bed normal
# precedes the decision and Marram seating follows FitGrass. Neither is
# simulated in the detached density replay, which still covers v2 through v5.
MEADOW = {
    "c92d69414af6ea7e766722dcd73d644f73cda22c": (  # 057
        {**LEGACY_HEADERS, "StoneClearance.h": "f4b89da20054ab84d7d8f51af53dba753967f160"},
        "5f75f3d5383cc58e1206b353a0f29ad22da56488"),
    "93780f908bce88c9e6a29c9d29a78509e6c61875": (  # 072
        {**LEGACY_HEADERS, "StoneClearance.h": "80184951d10121ed22b4e1a191e811cd332ef003"},
        "f71fa063a1b13a0135c0f4635e2ccc9ac3722f0d"),
    SEATED: (  # 073
        {**HEADERS, "StoneClearance.h": "80184951d10121ed22b4e1a191e811cd332ef003",
         "CoastRill.h": "2dddd953f4511908e358226bc0423be4d3966a40",
         "CoastRoots.h": "fd9ee1d5e8201922a40a4b5fc85b1125eeb3f40a"},
        "d8dae5693585c81f35624ce8ecf875597c507e18"),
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


def blob(data):
    return hashlib.sha1(b"blob %d\0" % len(data) + data).hexdigest()


def bounded(path):
    with path.open("rb") as stream:
        raw = stream.read(128 * 1024 + 1)
    if len(raw) > 128 * 1024:
        raise ValueError("Unexpected source length")
    data = raw.replace(b"\r\n", b"\n")
    return data.decode("utf-8"), blob(data)


def checked(path, expected):
    text, digest = bounded(path)
    if digest != expected:
        raise ValueError("Review changed input " + path.name)
    return text


def reviewed(root, *, smooth_bed=None):
    text, digest = bounded(root / SOURCE / "Meadow.cpp")
    if digest not in MEADOW:
        raise ValueError("Review changed placement")
    pins, _ = MEADOW[digest]
    headers = {name: bounded(root / SOURCE / name) for name in pins}
    found = {name: pair[1] for name, pair in headers.items()}
    smooth = digest == SEATED and found == {**pins, **SMOOTH_BED}
    if (not smooth and found != pins) or (smooth_bed is not None and smooth != smooth_bed):
        raise ValueError("Review mixed or changed meadow terrain inputs")
    return text, {name: headers[name][0] for name in HEADERS}


def meadow(root):
    return reviewed(root)[0]


def inputs(root):
    return reviewed(root)[1]


def change(old):
    digest = blob(old.encode("utf-8"))
    if digest not in MEADOW or old.count(ANCHOR) != 1 or old.count(ORIGINAL) != 1:
        raise ValueError("Review changed placement")
    result = old.replace(ANCHOR, ANCHOR + SELECT).replace(ORIGINAL, CANDIDATE)
    if blob(result.encode("utf-8")) != MEADOW[digest][1]:
        raise ValueError("Review changed placement output")
    return result


def patch(root):
    path = (SOURCE / "Meadow.cpp").as_posix()
    old = meadow(root)
    return "".join(difflib.unified_diff(old.splitlines(True), change(old).splitlines(True),
                                        "a/" + path, "b/" + path))


def fragment(text):
    # Counters compile out of the timed instantiations.
    return text.replace("FMath::Max", "std::max").replace("FMath::Clamp", "std::clamp").replace(
        HABITAT, "            if constexpr (Count) ++Calls;\n" + HABITAT)


def build(work, root):
    source, headers = reviewed(root)
    change(source)
    for name, data in headers.items():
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
