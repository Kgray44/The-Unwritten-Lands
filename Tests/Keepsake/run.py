"""Run from repo root with cl.exe on PATH and an admitted external scratch dir."""
import argparse
import io
import os
from pathlib import Path
import runpy
import subprocess
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[2]
SOURCE = Path("Source/UnwrittenLands")
PINS = {
    "Continuum": "ca305e8e5f1656fce0706085f160aa54c80563b1",
    "Touchstone": "d5f44cc180198cbfb69693c81417457333e39e05",
    "Headway": "01a7c92d801e54405e20f102d9ad4ea737d06514",
    "Fellowship": "f4698970511aa44fd638ecb49c739e584111a432",
    "Echoes": "4f4bd73a2ba30c3c34f095f979ee10e775115201",
}


def inputs(work):
    # Read immutable local blobs only. Never switch a sibling checkout.
    for owner, sha in PINS.items():
        paths = [SOURCE / owner]
        if owner == "Continuum":
            paths.extend(Path("Tests/Continuum") / name
                         for name in ("Fixture.h", "CampFixture.h", "cold_return.py"))
        archive = subprocess.check_output(
            ["git", "--no-lazy-fetch", "archive", "--format=zip", sha, "--",
             *(p.as_posix() for p in paths)], cwd=ROOT)
        with zipfile.ZipFile(io.BytesIO(archive)) as files:
            if sum(f.file_size for f in files.infolist()) > 1024**2:
                raise ValueError("unexpected owner input size")
            files.extractall(work)


def run(work, combined):
    env = dict(os.environ, TMP=str(work), TEMP=str(work))
    includes = [ROOT / SOURCE, ROOT / SOURCE / "Verdant", ROOT / SOURCE / "Engineering"]
    if combined:
        inputs(work)
        includes.extend([work / SOURCE, work / "Tests/Continuum", ROOT / SOURCE / "Quartermaster"])
    for name in (["Return"] if combined else ["Control", "Spring"]):
        exe = work / (name + ".exe")
        subprocess.run(["cl.exe", "/nologo", "/std:c++20", "/EHsc", "/permissive-", "/W4",
                        "/WX", "/utf-8", *("/I" + str(p) for p in includes),
                        str(ROOT / "Tests/Keepsake" / (name + ".cpp")), "/Fe" + str(exe),
                        "/link", "/INCREMENTAL:NO"], check=True, cwd=work, env=env)
        if combined:
            fixture = runpy.run_path(str(work / "Tests/Continuum/cold_return.py"))
            (work / "synthetic.sav").write_bytes(fixture["synthetic"]())
        for mode in (["press", "resume", "winter"] if combined else [None]):
            subprocess.run([exe, mode] if mode else [exe], check=True, cwd=work, env=env, timeout=30)


if __name__ == "__main__":
    cli = argparse.ArgumentParser()
    cli.add_argument("--scratch", required=True, type=Path)
    cli.add_argument("--combined", action="store_true")
    options = cli.parse_args()
    scratch = options.scratch.resolve(strict=True)
    if scratch == ROOT or ROOT in scratch.parents:
        raise ValueError("choose scratch outside the repository")
    with tempfile.TemporaryDirectory(dir=scratch) as folder:
        run(Path(folder), options.combined)
