"""Offline #82 controls. Run in an x64 MSVC developer shell from a full clone."""
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
SRC = ROOT / "Source/UnwrittenLands"
BIO = HERE.parent / "Biosphere"
CASES = """Atlas Contacts CorriesViews Couloirs CoveLedge CoveMask CovePatch Crags
CrestBake Cuesta FieldSites NorthBake Reflow Regions RibSite SeepageStand Shore
Tile Tors Tread UplandsSolo ValleyDetail ValleySurvey""".split()


def run(folder):
    subprocess.run([sys.executable, "-B", BIO / "WalkReplay.py", folder, "--passage"],
                   cwd=ROOT, check=True)
    mask = folder / "mask.txt"
    for case in CASES:
        for editor in ((1, 0) if case == "UplandsSolo" else (0,)):
            exe = folder / (case + ".exe")
            flags = ["/nologo", "/EHsc", "/O2", "/std:c++20", "/DWITH_EDITOR=" + str(editor),
                     "/DUE_BUILD_DEVELOPMENT=1", "/DBIOSPHERE_RIDGE", "/DBIOSPHERE_MARGIN",
                     "/fp:fast" if case == "UplandsSolo" and not editor else "/fp:precise"]
            for inc in (SRC, HERE, SRC / "Landscape", SRC / "Verdant/Biosphere",
                        BIO, folder, SRC / "Wildlife"):
                flags.extend(["/I", inc])
            subprocess.run(["cl", *flags, "/Fe:" + str(exe), HERE / (case + ".cpp")],
                           cwd=folder, check=True)
            args = {"Regions": [folder / "regions"], "CovePatch": [mask],
                    "UplandsSolo": [folder / "uplands.bin"]}.get(case, [])
            log = mask if case == "CoveMask" else folder / (case + str(editor) + ".txt")
            with log.open("wb") as out:
                subprocess.run([exe, *args], cwd=folder, stdout=out, check=True)
                if case == "CovePatch":
                    for mode in ("--survey", "--swash"):
                        subprocess.run([exe, mask, mode], cwd=folder, stdout=out, check=True)
            if case == "RibSite":
                subprocess.run([sys.executable, "-B", HERE / "CheckParting.py", log], cwd=folder, check=True)
            print("PASS", case, "WITH_EDITOR", editor, flush=True)


if __name__ == "__main__":
    with TemporaryDirectory() as scratch:
        run(Path(scratch))
