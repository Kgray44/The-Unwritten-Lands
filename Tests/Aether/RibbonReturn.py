"""Prove the remapped Next gesture and field dispatch across real terminal launches."""
import argparse
import pathlib
import shutil
import subprocess
import tempfile

root = pathlib.Path(__file__).resolve().parents[2]
src = root / "Source/UnwrittenLands"
tests = root / "Tests/Aether"
parser = argparse.ArgumentParser()
parser.add_argument("--sanitize", action="store_true")
args = parser.parse_args()
compiler = shutil.which("g++") or shutil.which("clang++")
if not compiler:
    raise SystemExit("Install a C++20 compiler.")
with tempfile.TemporaryDirectory() as tmp:
    folder = pathlib.Path(tmp)
    flags = ["-std=c++20", "-DTUL_PORTABLE_HYDROLOGY=1", "-Wall", "-Wextra", "-Werror", "-I", src]
    if args.sanitize:
        flags += ["-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-no-pie"]
    exe = folder / "walk"
    subprocess.run([compiler, *flags, tests/"RibbonGesture.cpp", "-o", folder/"press"], check=True)
    subprocess.run([folder/"press"], check=True)
    subprocess.run([compiler, *flags, src/"Aether/FirstLight.cpp", tests/"Walk.cpp", "-o", exe], check=True)

    def run(name, *lines):
        result = subprocess.run([exe, folder/name, "--shore"], text=True, capture_output=True,
                                input="\n".join([*lines, "quit", ""]), check=True, timeout=45)
        return result.stdout

    def check(text, *words):
        for word in words:
            if word not in text:
                raise AssertionError((word, text[-1100:]))

    route = (tests/"Ribbons.txt").read_text().splitlines()
    initial = run("trail", *route, "confirm", "confirm", "advance 2", "stow", "draw 3", "save")
    check(initial, "200 J upfront", "Shaft #101", "whisper 6 s", "598 J at #900", "Saved")
    cold = run("trail", "resume", "confirm", "ribbons", "draw 3", "confirm", "confirm", "confirm",
               "advance 20", "stow", "next ribbon", "confirm", "confirm", "aim", "cast", "steer", "bind", "stow", "save")
    check(cold, "◆ 3  updraft", "398 J at #900", "98 J at #900", "300 J (60 s)", "Saved")
    assert cold.count("Draw a ribbon again.") == 2 and "Refused" not in cold
    back = run("trail", "resume", "ribbons", "advance 20", "unbind", "natural", "save")
    check(back, "◆ 1  light", "200 J (40 s)", "298 J at #900", "Ordinary play.", "Saved")
    quiet = run("trail", "resume", "confirm", "ribbons")
    assert "◆" not in quiet and "J at #900" not in quiet
    stop = run("halt", *route, "confirm", "cancel", "confirm", "stow", "remove focus", "draw 1", "save")
    check(stop, "Draw a ribbon again.", "Fit the original core and focus first.", "600 J at #900", "Saved")
    field = run("garden", *route, "ribbon 2 dew stitch", "fit wheel", "fill header", "equip", "advance 1",
                "pulse slow", "advance 1", "pulse even", "advance 1", "pulse quick", "sketch even", "advance 1",
                "stow", "ribbon 2 dew stitch", "save")
    check(field, "Compare three pulses", "4 J + 100 mL", "Saved")
    roots = run("garden", "resume", "draw 2", "confirm", "confirm", "stow", "save")
    check(roots, "Roots +100 mL", "590 J at #900", "Saved")
    print("PASS cold Grimoire, single release, 298 J recovered balance, cancelled channel, 100 mL roots and 590 J")
