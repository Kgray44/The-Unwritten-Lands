"""Run the portable proxy in fresh processes. No player slots or live queue."""
import argparse
import importlib.util
from pathlib import Path
import subprocess
import tempfile


def run(exe, *args):
    subprocess.run([exe, *args], check=True, timeout=30)


def cold(exe, image, *args):
    run(exe, "evening", image, *args)
    saved = image.read_bytes()
    run(exe, "morning", image, *args)
    if image.read_bytes() != saved:
        raise RuntimeError("reader changed the original")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("scratch", type=Path)
    parser.add_argument("--continuum", type=Path, help="optional Continuum source checkout")
    args = parser.parse_args()
    work = args.scratch.resolve(strict=True)
    with tempfile.TemporaryDirectory(dir=work) as tmp:
        root = Path(tmp)
        run(work / "Controls.exe")
        cold(work / "Doorway.exe", root / "residents.bin")
        if args.continuum:
            helper = args.continuum / "Tests/Continuum/cold_return.py"
            spec = importlib.util.spec_from_file_location("continuum_fixture", helper)
            module = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(module)
            legacy = root / "synthetic.bin"
            legacy.write_bytes(module.synthetic())
            cold(work / "Willowbend.exe", root / "combined.bin", legacy)


if __name__ == "__main__":
    main()
