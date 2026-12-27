"""Run from a C++20 developer shell. Private owner checks require explicit local Git sources."""
import argparse
import json
from pathlib import Path
import runpy
import shutil
import subprocess
import tempfile
import zlib

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
RETURNS = ROOT / "docs/returns/Meridian"
SRC = "Source/UnwrittenLands/"
JOURNEY = "7a5a6f5fe089667ccf48841b6b671a0a5059799b"
COMPASS = "b2bf0efaf2e6903e35e43e8f9757324ae0cb018e"
HEADWAY = "ca43e6b0d5a8157268c725edff3e3c55c3ed40c8"
ECHOES = "4f4bd73a2ba30c3c34f095f979ee10e775115201"


def git(repo, *args):
    return subprocess.check_output(["git", "--no-lazy-fetch", "-C", str(repo), *args])


def compile_test(folder, name):
    exe = folder / (name + ".exe")
    source = str(HERE / (name + ".cpp"))
    if shutil.which("cl"):
        cmd = ["cl", "/nologo", "/std:c++20", "/EHsc", "/permissive-", "/utf-8",
               "/W4", "/WX", "/I.", "/I" + str(ROOT / SRC), source, "/Fe:" + exe.name]
    else:
        cmd = ["c++", "-std=c++20", "-Wall", "-Wextra", "-Werror", "-I.", "-I" + str(ROOT / SRC),
               source, "-o", exe.name]
    subprocess.run(cmd, cwd=folder, check=True)
    return exe


def stage(folder, owner, settings):
    target = folder / SRC
    paths = git(owner, "ls-tree", "-r", "--name-only", JOURNEY, SRC + "Exploration").decode().splitlines()
    for path in paths:
        if "/Tests/" in path and not path.endswith("/check_trail.py"):
            continue
        if path.endswith("JourneyProof.cpp"):
            continue
        out = folder / path
        out.parent.mkdir(exist_ok=True, parents=True)
        out.write_bytes(git(owner, "show", JOURNEY + ":" + path).replace(b"\r\n", b"\n"))
    for path in ["UI/WayfinderII/SurveyChart.h", "UI/WayfinderII/Chart.cpp", "UI/WayfinderAlbum.cpp"]:
        out = target / path
        out.parent.mkdir(exist_ok=True, parents=True)
        out.write_bytes((ROOT / SRC / path).read_bytes().replace(b"\r\n", b"\n"))
    for path in ["Compass/Units.h", "CompassNative/Measurements.h"]:
        out = folder / path
        out.parent.mkdir(exist_ok=True)
        out.write_bytes(git(settings, "show", COMPASS + ":" + SRC + path))
    shutil.copytree(ROOT / SRC / "Meridian", target / "Meridian")
    for label in ("Journey", "Wayfinder"):
        patch = RETURNS / (label + ".patch")
        for flags in (["--check"], [], ["--check", "--reverse"]):
            subprocess.run(["git", "apply", "--no-index", "--whitespace=error", *flags, str(patch)],
                           cwd=folder, check=True)
    chart = (target / "UI/WayfinderII/SurveyChart.h").read_text(encoding="utf-8")
    assert "GroundInk(Live,Size" in chart and "if (InkKey(E))" in chart and "SameReader()" in chart
    assert chart.count(".ShowPosition") == 3 and "if (ReportChanged) { ShowReport=false;" in chart
    assert "Access.Photo(" in (target / "UI/WayfinderII/Chart.cpp").read_text(encoding="utf-8")
    assert "ReadSurveyPrint(" in (target / "UI/WayfinderAlbum.cpp").read_text(encoding="utf-8")
    assert "JourneyOwner->Record(true)" in (target / "Meridian/ChartActions.inl").read_text(encoding="utf-8")
    print("Isolated Journey + Wayfinder patches applied, reverse checked", flush=True)
    return target / "Exploration"


def methods(folder, path):
    # Compile the source bodies unchanged. Replace only engine types and the
    # UObject admission boundary. Never put the private owner sources in Git.
    def section(file, start, end=None):
        s = (path / file).read_text(encoding="utf-8")
        i = s.index(start)
        return s[i:s.index(end, i) if end else None]

    export = [
        '#include "Source/UnwrittenLands/Exploration/' + header + '.h"'
        for header in ("Survey", "TrailInk", "WaterRecord", "MapRules", "NorthUp")
    ]
    export += [
        section("Trail.h", "namespace Journey").replace("private:", "public:"),
        "namespace Journey {",
        section("Trail.cpp", "FIntPoint FTrail::Cell", "FGuid FTrail::Landmark"),
        section("Trail.cpp", "static bool SplitPrint", "void FTrail::Open"),
        section("JourneyMap.h", "enum class EMapState", "// Optional historical point layer."),
        section("JourneyMap.cpp", "namespace MapRules", "FMapAccess FMapAccess::Open"),
        r"""
struct Local { FTrail Book; FGuid Selected;
    FGuid SharedCreek;
    TOptional<FVector> Pin,SharedPin;
    double PinExpiry=0.,ShareExpiry=0.,Now=0.;
    FVector Here()const{return {66,2,0};}
    bool HasTrip()const{return false;}
    const Local* GetWorld()const{return this;}
    double GetTimeSeconds()const{return Now;}
    FVector RelativeMetres(FVector P)const{return P;}
    bool Explored(FGuid World,FVector P)const{
        return World==Book.Region.World && Book.Survey.Contains(Book.SurveyCell(P));
    }
};
struct AHorizonController { Local* Reader; FRegion Actual; bool LocalOwner,SamePlayer; };
struct FMapAccess {
    FGuid BoundArrival{};
    Local* Resolve(AHorizonController* P)const {
        return MapRules::Current(P->Reader->Book.Region,P->Actual,1,1,
            P->LocalOwner,P->SamePlayer,true,false) ? P->Reader : nullptr;
    }
    bool Read(AHorizonController*,FMapSheet&)const;
    FMapLive Live(AHorizonController*)const;
    TOptional<FMapRecord> Detail(AHorizonController*)const;
    FMapPhoto Photo(AHorizonController*,FGuid,FGuid,const FString&,const FBlake3Hash*,const FFieldPrint*)const;
};
""",
        section("JourneyMap.cpp", "FMapLive FMapAccess::Live", "ERiverRead FMapAccess::ReadRivers"),
        section("JourneyMap.cpp", "bool FMapAccess::Read(", "bool FMapAccess::Activate"),
        section("JourneyMap.cpp", "TOptional<FMapRecord> FMapAccess::Detail"),
        r"""
namespace Terra::Province { constexpr unsigned Producer=22; }
namespace Journey {
struct Pose {
    Pose GetRotation()const{return {};}
    bool IsIdentity()const{return true;}
    FVector GetScale3D()const{return {1,1,1};}
    FVector GetLocation()const{return {};}
};
struct AIsland {
    FGuid WorldId;
    struct { int Version=9,Seed=42; } Recipe;
    int AuthoredRevision=1; unsigned Digest=173;
    Pose GetActorTransform()const{return {};}
};
struct TerrainStub {
    bool Valid()const{return true;}
    unsigned Seed()const{return 42;}
    unsigned Digest()const{return 21;}
    unsigned ChartSignature()const{return 20;}
};
struct ChartStub {unsigned Seed=42; unsigned Signature()const{return 20;}};
struct FProvinceSource {
    FRegion Signed; const TerrainStub* Terrain; const ChartStub* Layout; bool Supports;
};
namespace SurveySource {
""",
        section("ProvinceSurvey.cpp", "static bool Valid(const AIsland&", "TOptional<FRegion> CurrentRegion"),
        "}",
    ]
    (folder / "Replay.inc").write_text("\n".join(export), encoding="utf-8")


def fixture(folder, path):
    audit = runpy.run_path(str(path / "Tests/check_trail.py"))
    # Same synthetic Bank and Reeds IDs as Headway's HW01. No camera bytes.
    zero, bank, reeds, place = "0"*32, "a"*32, "b"*32, "e"*32
    key = b"synthetic-region".ljust(32, b".")
    rows = []
    raw = bytearray()

    def row(kind, n, e, text="", photo=zero, feature=0):
        mark = place if kind in (3, 4, 5, 6) else zero
        tick = 100 + len(rows)
        rows.append(f'{kind} {n} {e} {feature} {tick} {mark} {photo} "{text}"\n')
        data = audit["ROW"].pack(0x554c0101, key, kind, bytes.fromhex("1"*32),
            bytes.fromhex(mark), bytes.fromhex(photo), tick, n, e, 0, 0, 0, 0,
            feature, 1, len(text)) + text.encode("utf-16-le")
        raw.extend(audit["HEADER"].pack(len(data), zlib.crc32(data)) + data)

    row(0, 58, 2)
    row(1, 62, 2)
    row(1, 66, 2, feature=2)  # through a 64 m boundary
    row(3, 66, 2, "Waymark")
    row(4, 66, 2, "Cherry bend")
    row(6, 66, 2, "ScreenShot00001.png|" + "c"*64, bank)
    row(6, 66, 2, "ScreenShot00002.png|" + "d"*64, reeds)
    row(1, 70, 2)
    row(1, 70, 6)
    row(1, 66, 6)
    row(1, 66, 2)
    row(3, 66, 2, "Waymark")
    row(2, 122, -6)
    row(1, 126, -6)
    row(8, 126, -6)
    # Independent Win64 v1 audit of these same synthetic events.
    report = audit["audit"](raw, key, folder, province=True)
    assert report["places"] == 1 and report["visits"] == 2 and report["breaks"] == 1
    print("v1 fixture", json.dumps(report), "bytes", len(raw), flush=True)
    for name, blob, identity in (("wrong fingerprint", raw, b"x"*32),
                                 ("truncation", raw[:-1], key), ("damaged row", raw[:-1]+b"!", key)):
        try:
            audit["audit"](blob, identity)
        except ValueError:
            continue
        raise AssertionError(name)
    (folder / "events.txt").write_text("".join(rows), encoding="ascii")


def willow(folder):
    for name in ("WayfinderMenu.h", "WayfinderMenu.cpp", "WayfinderStyle.cpp", "WayfinderAlbum.cpp"):
        path = Path(SRC) / "UI" / name
        (folder / path).parent.mkdir(exist_ok=True, parents=True)
        if not (folder / path).exists():
            (folder / path).write_bytes((ROOT / path).read_bytes().replace(b"\r\n", b"\n"))
    hook = git(ROOT, "show", HEADWAY + ":docs/returns/Headway/Wayfinder.patch")
    subprocess.run(["git", "apply", "--no-index", "-"], cwd=folder, input=hook, check=True)
    for revision, paths in ((HEADWAY, ("Headway/Curiosities.h", "Headway/JournalRecord.h",
                                      "Headway/ObservedMill.h")),
                            (ECHOES, ("Echoes/MillHistory.h", "Echoes/Willowbend.h"))):
        for path in paths:
            dest = folder / path
            dest.parent.mkdir(exist_ok=True)
            dest.write_bytes(git(ROOT, "show", revision + ":" + SRC + path))
    subprocess.run([compile_test(folder, "ValleyTests")], cwd=folder, check=True)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--journey", type=Path)
    cli.add_argument("--willow", action="store_true")
    cli.add_argument("--compass", type=Path, default=ROOT)
    opts = cli.parse_args()
    with tempfile.TemporaryDirectory(prefix="mr01-") as tmp:
        folder = Path(tmp).resolve()
        subprocess.run([compile_test(folder, "InkTests")], cwd=folder, check=True)
        if opts.journey:
            source = stage(folder, opts.journey.resolve(), opts.compass.resolve())
            methods(folder, source)
            exe = compile_test(folder, "ReturnTests")
            fixture(folder, source)
            for phase in ("walk", "restart"):
                subprocess.run([exe, phase], cwd=folder, check=True)
        if opts.willow:
            willow(folder)


if __name__ == "__main__":
    main()
