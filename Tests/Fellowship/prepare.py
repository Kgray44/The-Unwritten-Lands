"""Assemble only the pinned portable dependencies in an empty scratch tree."""
import io
import os
from pathlib import Path
import subprocess
import sys
import zipfile

BASE = "0137dd5dfc35f273d7cf38dbfc05e8cb9919f6fe"
PINS = {
    "d5f44cc180198cbfb69693c81417457333e39e05": ["Touchstone/Intent.h", "Touchstone/Companionship.h"],
    "03aaf6560a29bf96229162b4a0caf334960a0677": ["Echoes/Willowbend.h"],
    "7b43fe4efa2369ad33965452667f17040b66e101": ["Artisan/BeamStudy.h", "Artisan/BankGather.h", "Artisan/BeamCut.h",
                                                 "Artisan/BeamReceipt.h", "Tests/Artisan/Willowbend.cpp"],
    "54d58418dbbeea64bd359be54dad680cbc92ed12": ["Keystone/"],
    "9fa6802055443c91cf886a10176a6ae312e79b79": ["Quartermaster/BeamDelivery.h"],
    "ca305e8e5f1656fce0706085f160aa54c80563b1": ["Continuum/", "Tests/Continuum/Fixture.h",
                                                 "Tests/Continuum/cold_return.py"],
    "fed53a18db2757e01e8c654bc415ca9bc70eccf8": ["Architect/", "Homestead/HomeSpan.h"],
}


def main():
    root = Path(__file__).resolve().parents[2]
    out = Path(sys.argv[1]).resolve() / "Union"
    if out.is_relative_to(root) or out.exists():
        raise SystemExit("Use a fresh private scratch directory outside the repository")
    out.mkdir()
    written = 0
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
