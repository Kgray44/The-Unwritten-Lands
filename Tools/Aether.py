"""Offline C++20 practice. No Unreal, Foundry or profile access."""
import argparse
import pathlib
import shutil
import subprocess
import tempfile

root = pathlib.Path(__file__).resolve().parents[1]
src = root / "Source/UnwrittenLands"
parser = argparse.ArgumentParser()
parser.add_argument("--play", type=pathlib.Path, metavar="JOURNAL")
parser.add_argument("--sanitize", action="store_true")
args = parser.parse_args()
compiler = shutil.which("g++") or shutil.which("clang++")
if not compiler:
    raise SystemExit("Install a C++20 compiler (g++ or clang++).")
flags = ["-std=c++20", "-Wall", "-Wextra", "-Werror", "-I", src]
if args.sanitize:
    flags += ["-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-no-pie"]
with tempfile.TemporaryDirectory() as tmp:
    folder = pathlib.Path(tmp)
    journal = folder / "light"
    names = ["Checks", "Custody", "Manuscript", "Receiver", "Weather", "Mooring", "Field", "Outing", "Wing"]
    if (src / "Compass/WorldRules.h").exists() and (src / "Artisan/BankGather.h").exists() and (root / "Tests/Aether/Compass.cpp").exists():
        flags.extend(["-DAETHER_WITH_BANK_GATHER=1", "-DAETHER_WITH_COMPASS=1"])
        names.append("Compass")
    if (src / "Architect/Beam.h").exists():
        flags.append("-DAETHER_WITH_BEAM=1")
    model = folder / "FirstLight.o"
    subprocess.run([compiler, *flags, "-c", src / "Aether/FirstLight.cpp", "-o", model], check=True)
    for name in (["Walk"] if args.play else [*names, "Walk"]):
        exe = folder / name
        subprocess.run([compiler, *flags, model,
                        root / f"Tests/Aether/{name}.cpp", "-o", exe], check=True)
        if name != "Walk":
            subprocess.run([exe], check=True)
    if args.play:
        raise SystemExit(subprocess.call([exe, args.play]))
    for steps, expected in [
        ("awakening prepared equip light aim cast steer bind advance_20 save quit", "binding 8 200 J"),
        ("resume advance_39", "binding 8 5 J"),
        ("resume advance_40", "binding 8 0 J"),
        ("resume stow gift_staff advance_5 save quit", "Sera holds staff"),
        ("resume sera_return_staff unbind disassemble", "core #41 475 J at #9"),
    ]:
        result = subprocess.run([exe, journal], text=True, check=True, capture_output=True,
                                input=steps.replace(" ", "\n").replace("_", " ")+"\n")
        if expected not in result.stdout or "Refused" in result.stdout:
            raise SystemExit(result.stdout)
        print("PASS", expected)
