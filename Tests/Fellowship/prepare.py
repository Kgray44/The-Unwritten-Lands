"""Assemble only the pinned portable dependencies in an empty scratch tree."""
import io
import os
from pathlib import Path
import subprocess
import sys
import zipfile

BASE = "0137dd5dfc35f273d7cf38dbfc05e8cb9919f6fe"
PINS = {
    "102592add36273a62c48f5227bab84645525a3f2": ["Touchstone/Intent.h", "Touchstone/Companionship.h"],
    "a0499ffd00cb68d9057743839fd765b3cf93ffaf": ["Echoes/Willowbend.h", "Echoes/MillHistory.h",
                                                 "Echoes/Interior.h", "Echoes/Reach.h", "Echoes/Drive.h",
                                                 "Echoes/PinnedSite.h", "Echoes/Observer.h", "Echoes/Sight.h",
                                                 "Echoes/MillFixtureUE.h", "Echoes/ProtectedWalk.h",
                                                 "Echoes/RestoredBay.h"],
    "245d0cd83d51c46bff0d52fa5ef1e60636b46a3a": ["Artisan/BeamStudy.h", "Artisan/BankGather.h", "Artisan/BeamCut.h",
                                                 "Artisan/BeamReceipt.h", "Tests/Artisan/Willowbend.cpp"],
    "54d58418dbbeea64bd359be54dad680cbc92ed12": ["Keystone/"],
    "9fa6802055443c91cf886a10176a6ae312e79b79": ["Quartermaster/BeamDelivery.h"],
    "ca305e8e5f1656fce0706085f160aa54c80563b1": ["Continuum/", "Tests/Continuum/Fixture.h",
                                                 "Tests/Continuum/cold_return.py"],
    "050708f47cb96ed6e7f801eaf72f01a0ce042eae": ["Architect/", "Homestead/HomeSpan.h"],
}


def main():
    root = Path(__file__).resolve().parents[2]
    out = Path(sys.argv[1]).resolve() / "Union"
    if out.is_relative_to(root) or out.exists():
        raise SystemExit("Use a fresh private scratch directory outside the repository")
    out.mkdir()
    # Architect's combined gate includes this sibling by relative path.
    visit = Path("Source/UnwrittenLands/Fellowship/Visit.h")
    (out / visit).parent.mkdir(parents=True)
    (out / visit).write_text('#include "' + (root / visit).as_posix() + '"' + chr(10), encoding="utf8")
    written = (out / visit).stat().st_size
    for rev, paths in [(BASE, [""]), *PINS.items()]:
        names = [p if p.startswith("Tests/") else "Source/UnwrittenLands/" + p for p in paths]
        data = subprocess.check_output(["git", "archive", "--format=zip", rev, "--", *names],
                                       env=dict(os.environ, GIT_NO_LAZY_FETCH="1"), cwd=root)
        with zipfile.ZipFile(io.BytesIO(data)) as archive:
            for entry in archive.infolist():
                if entry.is_dir() or not entry.filename.endswith((".h", ".inl", ".cpp", ".py")):
                    continue
                if rev == BASE and entry.filename.endswith(".cpp"):
                    continue
                written += entry.file_size
                dest = (out / entry.filename).resolve()
                if written > 32 * 1024**2 or not dest.is_relative_to(out):
                    raise SystemExit("Invalid input or oversize overlay")
                dest.parent.mkdir(parents=True, exist_ok=True)
                dest.write_bytes(archive.read(entry))
        print(rev, *names)


if __name__ == "__main__":
    main()
