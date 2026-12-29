"""Cold lantern measurements, bad predictions, learned cutoff and recovery."""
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

    route = (tests/"Nightwatch.txt").read_text().splitlines()
    start = play("bend", *route, "stow")
    assert "bright 20 J · low 4 J" in start and "296 J at #900" in start
    prior = (temp/"bend").read_bytes()
    report = play("bend", "wick", "watch 120", "lamp bearing", "wick")
    assert "Predict high" in report and prior == (temp/"bend").read_bytes()
    partial = play("bend", "equip", "predict split", "advance 5", "stow")
    assert "255 J · 1 W · 3 s to cutoff" in partial
    learned = play("bend", "advance 3", "wick")
    assert "verified" in learned and "30 s bright then 90 s low" in learned
    timed = play("bend", "equip", "watch 120", "stow", "advance 29")
    assert "107 J · 5 W · 91 s to cutoff" in timed
    edge = play("bend", "advance 1", "wick")
    assert "102 J · 1 W · 90 s to cutoff" in edge
    late = play("bend", "advance 1000000", "wick")
    assert "Shutter closed · 12 J left" in late and "294 J at #900" in late
    back = play("bend", "unbind", "unbind", "natural", "wick")
    assert "306 J at #900" in back and "Archived observations" in back
    miss = play("err", *route, "predict low", "advance 8", "watch 120", "wick", "stow")
    assert "Low crossed out" in miss and "Verify a prediction first" in miss
    retry = play("err", "equip", "predict split", "advance 8", "watch 240", "watch 120", "stow", "wick")
    assert "Low crossed out" in retry and "Not enough light" in retry and "24 s bright + 96 s low" in retry
    off = play("err", "advance 1", "stop watch", "advance 1", "unbind")
    assert "510 J at #900" in off, off[-700:]
    study = play("notes", *route[:6], "note Willow and water", "learn leaf1 Sun 5 30 East 1 2 1",
                 *route[6:], "predict split", "advance 8", "stow", "natural", "leaves")
    assert "Dormant field leaves" in study and "Copied diagrams · 1" in study and "Verified #" in study, study[-1300:]
    journal = (temp/"notes").read_bytes()
    archived = play("notes", "leaves", "watch 120")
    assert "Willow and water" in archived and (temp/"notes").read_bytes()==journal
    public = play("notes", "awakening", "share")
    assert "leaf1 " in public and "Willow and water" not in public and "Verified #" not in public
    bench = play("repair", *(tests/"Cuff.txt").read_text().splitlines(), "leaves")
    assert "Last wash · 39.3445 kPa" in bench and "Last pulse · 0 J of 4 J" in bench
    print("PASS private index, copied claim, dormant notebook, public pattern and prior grip experiment")
    print("PASS Nightwatch cold observations, split experiment, late cutoff, retry, manual override and recovery")
