"""MSVC developer prompt. Use a new private scratch directory after host reserve checks."""
import os
from pathlib import Path
import shutil
import subprocess
import sys

BASE = "0137dd5dfc35f273d7cf38dbfc05e8cb9919f6fe"
PINS = {
    "Artisan": "245d0cd83d51c46bff0d52fa5ef1e60636b46a3a",
    "Keystone": "54d58418dbbeea64bd359be54dad680cbc92ed12",
    "Quartermaster": "9fa6802055443c91cf886a10176a6ae312e79b79",
    "Architect": "050708f47cb96ed6e7f801eaf72f01a0ce042eae",
    "Fellowship": "c1be75a741c4a35a07679e5408b493e70b6d7b8f",
    "Continuum": "ca305e8e5f1656fce0706085f160aa54c80563b1",
    "Headway": "32fddbb755c9a83047236fcc26e8a39e3e5c0a11",
    "WildwoodStudio": "c2add2d71e0d270e4cef56ad1c6dd62e88b54ec5",
}
root = Path(__file__).resolve().parents[2]
src = Path("Source/UnwrittenLands")
stage = Path(sys.argv[1]).resolve()


def git(*args):
    return subprocess.check_output(["git", "--no-lazy-fetch", *args], cwd=root)


def prepare():
    stage.mkdir()
    shutil.copytree(root / src, stage / src, ignore=shutil.ignore_patterns("*.cpp"))
    for owner, rev in PINS.items():
        paths = [src / owner]
        if owner == "WildwoodStudio":
            paths = [paths[0] / (name + ".h") for name in
                     ("StudioTerrain", "StudioRosewaterLayout", "StudioRockShelfRelief")]
        elif owner == "Headway":
            paths = [src / owner / name for name in ("Curiosities.h", "JournalRecord.h", "ObservedMill.h", "VisitingMill.h")]
            paths.append(Path("Tests/Headway/Willowbend.cpp"))
        elif owner == "Architect":
            paths += [src / "Homestead/HomeSpan.h", Path("Tests/Architect/Return.cpp")]
        elif owner == "Artisan":
            paths.append(Path("Tests/Artisan/Willowbend.cpp"))
        elif owner == "Continuum":
            paths += [Path("Tests/Continuum/Fixture.h"), Path("Tests/Continuum/cold_return.py")]
        # Only the owner's changed headers and named specialist fixtures, no assets.
        files = git("diff", "--diff-filter=AM", "--name-only", BASE, rev, "--",
                    *(p.as_posix() for p in paths)).decode().splitlines()
        for file in files:
            if file.startswith("Source/") and not file.endswith(".h"):
                continue
            dest = stage / file
            assert dest.resolve().is_relative_to(stage) and dest.suffix in (".h", ".cpp", ".py")
            dest.parent.mkdir(exist_ok=True, parents=True)
            dest.write_bytes(git("show", rev + ":" + file))


def run(*args, folder=stage):
    subprocess.run(args, check=True, cwd=folder, timeout=90)


def build(unit, file, *options):
    run("cl.exe", "/nologo", "/std:c++20", "/EHsc", "/permissive-", "/fp:precise",
        "/utf-8", "/O2" if unit in ("Rosewater", "Mapped") else "/Od", "/W4", "/WX", "/I", src, "/I", src / "Engineering",
        "/I", "Tests/Continuum", "/I", root / "Tests/Ingenuity/FiniteStore", *options,
        "/Fo" + unit + ".obj", "/Fe" + unit + ".exe", file,
        "/link", "/INCREMENTAL:NO", "/STACK:8388608")


def owners():
    build("Cut", "Tests/Artisan/Willowbend.cpp")
    run(stage / "Cut.exe", "write", "cut.bin")
    build("Beam", "Tests/Architect/Return.cpp")
    sys.path.insert(0, str(stage / "Tests/Continuum"))
    from cold_return import synthetic
    (stage / "legacy.sav").write_bytes(synthetic())
    run(stage / "Beam.exe", "prepare", "forward", "first.stage", "ok")
    run(stage / "Beam.exe", "fit", "forward", "second.stage", "ok")
    run(stage / "Beam.exe", "rejoin", "forward", "third.stage", "ok")
    # Independent roof control. The EC01 copies use only generations 1 and 2.
    run(stage / "Beam.exe", "roof", "forward", "cover.stage", "ok")
    run(stage / "Beam.exe", "cover", "forward", "verify.stage", "ok")


def walks():
    build("Visit", root / "Tests/Echoes/Visit.cpp", "/I", "Source")
    for choice in ("quiet", "repair"):
        trial = stage / choice
        trial.mkdir()
        for name in ("legacy.sav", "1.visible", "cut.bin"):
            shutil.copyfile(stage / name, trial / name)
        if choice == "repair":
            shutil.copyfile(stage / "2.visible", trial / "2.visible")
        run(stage / "Visit.exe", "walk", choice, folder=trial)
        before = {p: p.read_bytes() for p in trial.iterdir()}
        run(stage / "Visit.exe", "return", choice, folder=trial)
        if before != {p: p.read_bytes() for p in trial.iterdir()}:
            raise AssertionError("a read changed a private generation")


    for filename in ("start.pin", "1.visible", "cut.bin", "a.private", "b.private"):
        if (stage / "quiet" / filename).read_bytes() != (stage / "repair" / filename).read_bytes():
            raise AssertionError("the two copies diverged before the repair")


def mapped(directory):
    import json
    import re
    plan = json.loads((directory / "Plan.json").read_text(encoding="utf-8-sig"))
    case, = plan["cases"]
    if case["source"] != "a8f840ad1f84f83adfc7f14a3c672c72ea6eb90a" or not case["tu"].endswith("/HanamiAstra03SignedReachActual.cpp"):
        raise ValueError("expected the reviewed Hanami first-seed geometry case")
    for name in ("StudioTerrain.h", "StudioRosewaterLayout.h", "StudioRockShelfRelief.h"):
        path = src / "WildwoodStudio" / name
        if git("show", case["source"] + ":" + path.as_posix()) != (stage / path).read_bytes():
            raise ValueError("terrain version changed")
    folder = directory / "Case0"
    files = [folder / (label + "Geometry.bin") for label in ("Control", "Candidate")]
    if any(f.stat().st_size != 40036344 for f in files):
        raise ValueError("unexpected geometry layout")
    log = (folder / "test.log").read_text()
    if "exact_control_bytes=1 exact_host_height_normals=1 exact_wet=1" not in log:
        raise ValueError("missing reviewed control")
    edges = [line for line in log.splitlines() if line.startswith("ASTRA03_SIGNED_REACH scene=Bank ")]
    if len(edges) != 24 or any(" kind=1 " not in line or " protected_access=1 " not in line for line in edges):
        raise ValueError("signed bank protection changed, review nominations first")
    with (stage / "strips.txt").open("x") as out:
        for key in ("historical", "cutbank"):
            rows = re.findall(r"^BANK_ROUTE_STRIP owner=" + key + r" index=(\d+) a=(\S+) b=(\S+) radius=(\S+)$", log, re.M)
            if [int(row[0]) for row in rows] != list(range(7)):
                raise ValueError("missing or duplicate walk strips")
            for _, a, b, radius in rows:
                xy = (*a.split(","), *b.split(","), radius)
                if len(xy) != 5:
                    raise ValueError("invalid walk strip")
                print(*map(float, xy), file=out)
    build("Mapped", root / "Tests/Echoes/Mapped.cpp")
    run(stage / "Mapped.exe", *files)


if __name__ == "__main__":
    prepare()
    os.environ["TMP"] = os.environ["TEMP"] = str(stage)
    if len(sys.argv) == 4 and sys.argv[2] == "--mapped":
        mapped(Path(sys.argv[3]).resolve())
        sys.exit(0)
    if len(sys.argv) > 2 and sys.argv[2] != "--owners-only":
        raise ValueError("expected --owners-only")
    for case in (() if len(sys.argv) > 2 else ("Bay", "Interior", "Rosewater")):
        build(case, root / ("Tests/Echoes/" + case + ".cpp"))
        run(stage / (case + ".exe"))
    owners()
    walks()
    build("Print", "Tests/Headway/Willowbend.cpp")
    for action in ("ford", "mill", "return", "verify"):
        run(stage / "Print.exe", action, "print.private")
