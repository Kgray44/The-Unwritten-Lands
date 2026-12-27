"""Optional Windows owner rehearsal. Run from an x64 VS shell with a fresh private directory."""
import io
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile

# Immutable source inputs only. No checkout changes, downloads, queue or native launches.
ROOT = Path(__file__).resolve().parents[2]
SOURCE = "Source/UnwrittenLands"
PINS = (
    ("0137dd5dfc35f273d7cf38dbfc05e8cb9919f6fe", SOURCE),
    ("ec6cef97313af44891b39534b9e9eb473d1a2f03", f"{SOURCE}/Compass/Units.h"),
    ("9594eeff82fd47db034895159128a0257ef7a935", *(f"{SOURCE}/Quartermaster/{name}.h" for name in
        ("NaturalSourceRegistry", "NaturalTwigMaterial", "NaturalTwigPickup", "WorldGatherInventory", "WorldGatherProposal"))),
    ("ee91a05885e0238bd2c63bb46975cfa1f7a25b72", f"{SOURCE}/Quartermaster/BeamDelivery.h"),
    ("4b7b93c6ee0b017cc97e3120a95b87fdd8e4eccf", f"{SOURCE}/Artisan", "Tests/Artisan/Willowbend.cpp"),
    ("03aaf6560a29bf96229162b4a0caf334960a0677", f"{SOURCE}/Echoes/Willowbend.h"),
    ("5a8d5c25b1e9095b3101381e8fb3b0330ea8efed", f"{SOURCE}/Architect", f"{SOURCE}/Homestead/HomeSpan.h",
     "Tests/Architect/Return.cpp", "Tests/Architect/cold.py"),
    ("ca305e8e5f1656fce0706085f160aa54c80563b1", f"{SOURCE}/Continuum", "Tests/Continuum/Fixture.h",
     "Tests/Continuum/cold_return.py"),
    ("f4698970511aa44fd638ecb49c739e584111a432", f"{SOURCE}/Fellowship/Visit.h"),
)


def stage(work):
    for sha, *paths in PINS:
        data = subprocess.check_output(["git", "--no-lazy-fetch", "archive", "--format=tar", sha, *paths], cwd=ROOT)
        with tarfile.open(fileobj=io.BytesIO(data)) as archive:
            for entry in archive:
                if not entry.isfile() or not entry.name.endswith((".h", ".inl", ".cpp", ".py")):
                    continue
                target = work / entry.name
                if not target.resolve().is_relative_to(work) or entry.size > 1 << 20:
                    raise ValueError(entry.name)
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(archive.extractfile(entry).read())
    for path in (f"{SOURCE}/Keystone", "Tests/Keystone"):
        shutil.copytree(ROOT / path, work / path, ignore=shutil.ignore_patterns("__pycache__"))


def main(work):
    if work.is_relative_to(ROOT) or not shutil.which("cl.exe"):
        raise SystemExit("Use an x64 developer shell and a new private directory outside the checkout.")
    work.mkdir()
    stage(work)
    os.chdir(work)
    os.environ["TMP"] = os.environ["TEMP"] = str(work)

    def run(*args):
        subprocess.run(args, check=True, timeout=120)

    def build(name, path, *options):
        run("cl.exe", "/nologo", "/EHsc", "/std:c++20", "/permissive-", "/utf-8", "/W4", "/WX", "/O2",
            f"/I{SOURCE}", f"/I{SOURCE}/Verdant", f"/I{SOURCE}/Engineering", "/ITests/Continuum",
            "/ITests/Keystone", *options, f"/Fo{name}.obj", f"/Fe{name}.exe", path, "/link", "/INCREMENTAL:NO")
        return work / (name + ".exe")

    run(build("Gather", "Tests/Keystone/Gather.cpp"))
    cut = work / "cut.bin"
    artisan = build("Artisan", "Tests/Artisan/Willowbend.cpp", "/DARTISAN_TEST_NEIGHBORS")
    run(artisan, "write", cut)
    run(artisan, "read", cut)
    run(build("Repair", "Tests/Keystone/Repair.cpp"), cut)
    cold = build("Return", "Tests/Architect/Return.cpp")
    run(sys.executable, "-B", "Tests/Architect/cold.py", cold, cut, "Tests/Continuum", work)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("Owners.py <new-private-directory>")
    main(Path(sys.argv[1]).resolve())
