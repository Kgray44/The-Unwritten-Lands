"""Portable C++20 routes. Use an x64 MSVC developer shell and external scratch."""
import argparse
import os
import runpy
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "Source/UnwrittenLands"

# Optional test dependencies only. No worktree or checkout changes.
INPUTS = {
    "2748b6317e393095602ee59a42d6628b576a2990": [
        "Hearth/Corner.h", "Hearth/Home.h", "Tests/Hearth/Fixture.h", "Tests/Hearth/Company.cpp"],
    "e661977b329d9aec19b23998321c8ccc071ca32e": ["Character/ExplorerReading.h"],
    "17847ff75889c4f0898caa020b96c63ac02697a9": ["Traverse/TravellingGesture.h"],
    "f4698970511aa44fd638ecb49c739e584111a432": ["Fellowship/Visit.h"],
    "a81c91c9763c8d9fdb542ffff44cbe66185e4ae1": [
        "Keepsake/ObjectHistory.h", "Keepsake/FirstVisit.h", "Keepsake/JournalLink.h",
        "Keepsake/PageRecord.h", "Keepsake/Reading.h", "Keepsake/SpringPage.h",
        "Keepsake/BookControls.h", "Tests/Keepsake/Outing.h", "Tests/Keepsake/Return.cpp"],
    "ca305e8e5f1656fce0706085f160aa54c80563b1": [
        "Continuum/Camp.h", "Continuum/Generation.h", "Continuum/Repair.h", "Continuum/WaymarkView.h",
        "Tests/Continuum/CampFixture.h", "Tests/Continuum/Fixture.h", "Tests/Continuum/cold_return.py"],
    "f9ba4937eb4205a9f801deb5c5419553e3f00943": ["Headway/JournalRecord.h", "Headway/Curiosities.h"],
    "03aaf6560a29bf96229162b4a0caf334960a0677": ["Echoes/Willowbend.h"],
}


def owner_headers(folder):
    def git(*args):
        return subprocess.check_output(["git", "--no-lazy-fetch", *args], cwd=ROOT)

    for rev, files in INPUTS.items():
        print(files[0].split("/")[0], rev, flush=True)
        for name in files:
            path = name if name.startswith("Tests/") else "Source/UnwrittenLands/" + name
            item = rev + ":" + path
            if int(git("cat-file", "-s", item)) > 128 * 1024:
                raise ValueError(item)
            target = folder / name.removeprefix("Tests/")
            target.parent.mkdir(exist_ok=True)
            target.write_bytes(git("show", item))


def run(work, combined, only):
    env = dict(os.environ, TMP=str(work), TEMP=str(work))
    includes = [work, SOURCE, SOURCE / "Touchstone", SOURCE / "Character"]
    cases = [Path(__file__).with_name(name + ".cpp").resolve() for name in ("Intent", "Evening")]
    if combined:
        owner_headers(work)
        includes += [work / "Continuum", SOURCE / "Engineering", SOURCE / "Verdant", SOURCE / "Quartermaster"]
        cases += [Path(__file__).with_name("Willowbend.cpp").resolve(),
                  work / "Hearth/Company.cpp", work / "Keepsake/Return.cpp"]
    if only:
        cases = [p for p in cases if p.stem in only]
        if set(only) != {p.stem for p in cases}:
            raise ValueError("Unknown case or missing --combined")
    for case in cases:
        flags = ["/DHEARTH_TOUCHSTONE"] if case.name == "Company.cpp" else []
        exe = work / (case.stem + ".exe")
        subprocess.run(["cl.exe", "/nologo", "/std:c++20", "/permissive-", "/EHsc", "/W4",
                        "/WX", "/utf-8", *flags, *("/I" + str(p) for p in includes),
                        str(case), "/Fe" + str(exe), "/link", "/INCREMENTAL:NO"],
                       check=True, cwd=work, env=env, timeout=90)
        if case.stem == "Return":
            fixture = runpy.run_path(str(work / "Continuum/cold_return.py"))
            (work / "synthetic.sav").write_bytes(fixture["synthetic"]())
            for mode in ("press", "resume", "winter"):
                subprocess.run([exe, mode], check=True, cwd=work, env=env, timeout=20)
        else:
            subprocess.run([exe], check=True, cwd=work, env=env, timeout=20)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--scratch", type=Path, required=True)
    cli.add_argument("--combined", action="store_true")
    cli.add_argument("cases", nargs="*")
    args = cli.parse_args()
    scratch = args.scratch.resolve(strict=True)
    if scratch == ROOT or ROOT in scratch.parents:
        raise ValueError("Choose an external scratch directory")
    with tempfile.TemporaryDirectory(dir=scratch) as folder:
        run(Path(folder), args.combined, args.cases)
