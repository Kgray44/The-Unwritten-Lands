"""Run actual terminal processes at dry fit, measurement, inscription and lamp return."""
from pathlib import Path
import argparse
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
src = root/"Source/UnwrittenLands"
tests = root/"Tests/Aether"
parser = argparse.ArgumentParser()
parser.add_argument("--sanitize", action="store_true")
args = parser.parse_args()
compiler = shutil.which("g++") or shutil.which("clang++")
if not compiler:
    raise SystemExit("Install a C++20 compiler.")
with tempfile.TemporaryDirectory() as directory:
    temp = Path(directory)
    exe = temp/"walk"
    flags = ["-std=c++20", "-DTUL_PORTABLE_HYDROLOGY=1", "-Wall", "-Wextra", "-Werror", "-I", src]
    if args.sanitize:
        flags += ["-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-no-pie"]
    subprocess.run([compiler, *flags, src/"Aether/FirstLight.cpp", tests/"Walk.cpp", "-o", exe], check=True)

    def play(book, *lines):
        journal = temp/book
        start = ["resume"] if journal.exists() else []
        result = subprocess.run([exe, journal, "--shore"], text=True, capture_output=True, check=True,
                                input="\n".join([*start, *lines, "save", "quit", ""]), timeout=45)
        assert "Saved" in result.stdout, result.stdout[-1000:]
        return result.stdout

    walk = (tests/"FirstSteps.txt").read_text().splitlines()
    dry = play("reed", *walk[:9])
    assert "mount · Seat aligned" in dry and "600 J at #9 " in dry, dry[-1000:]
    ink = play("reed", *walk[9:])
    assert "Measured on #102 · 10 J in 2 s" in ink and "590 J at #900" in ink, ink[-1000:]
    book = play("reed", "study 120", "share")
    assert "leaf1 Homecoming 2 120" in book and "Homecoming v2" in book, book[-1000:]
    share = next(row[2:] for row in book.splitlines() if row.startswith("> leaf1 "))
    assert "#" not in share and "origin" not in share
    learner = play("other", "millbank", "inspect", "sketch", "learn "+share, "recall 1", "study 120", "lesson")
    assert "Measure one free mote" in learner and "Core #41 · gather" not in learner, learner[-1000:]
    home = play("reed", *(["next"]*7), "advance 60")
    assert "120 J (60 s)" in home and "350 J at #900" in home, home[-1000:]
    receipt = home.split("placed lantern, binding ")[-1].split()[0]
    back = play("reed", "lesson", "unbind", "unbind", "natural")
    assert f"binding {receipt} 120 J" in back and "470 J at #900" in back and back.count("Socket released.")==1, back[-1000:]
    quiet = play("reed", "lesson", "next", "study 60")
    assert "First Light   /" not in quiet and "Measured on" not in quiet and "Homecoming" not in quiet
    failed = play("stone", "millbank", "follow scarred", *(["next"]*9), "advance 1", "stow", "study 60")
    assert "595 J at #900" in failed and "Measure one free mote" in failed, failed[-1000:]
    print("PASS separate dry fit, trial, plan, lamp, return, reader and Natural. Binding", receipt, "470 J residual.")
