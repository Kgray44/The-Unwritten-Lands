"""Drive two real catchment heads, interrupt the seal test and return to the lamp."""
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

    route = (tests/"Cuff.txt").read_text().splitlines()
    wet = play("ridge", *route)
    assert "39.3445 kPa" in wet and "48 mL below · cup 2 mL" in wet and "596 J in 41" in wet
    before = (temp/"ridge").read_bytes()
    held = play("ridge", "scope", "refit grip", "cross wrap", "natural", "detach core",
                "dock pair", "fill header", "equip", "wash grip", "cuff")
    assert "Accepted grip pulse · 0 deg" in held and before == (temp/"ridge").read_bytes(), held[-800:]
    loose = play("ridge", "freeze scope", "drain cuff", "advance 1", "probe grip", "scope", "live scope")
    assert "1.4 J load" in loose and "Frozen grip pulse · 0 deg" in loose and "Accepted grip pulse · 45 deg" in loose
    fixed = play("ridge", "advance 1", "cross wrap", "wash grip", "advance 1", "probe grip", "zoom")
    assert "973 mL above · 100 mL below" in fixed and "falling sample 19" in fixed and "588 J in 41" in fixed
    lamp = play("ridge", "refit grip", "equip", "light", "aim", "cast", "steer", "bind", "stow")
    assert "288 J at #900" in lamp and "300 J (60 s)" in lamp
    back = play("ridge", "cuff", "advance 2")
    assert "1 verified · same assembly" in back and "290 J (58 s)" in back, back[-800:]
    lift = play("ridge", "equip", "pulse slow", "advance 1", "pulse even", "advance 1", "pulse quick",
                "sketch slow", "advance 1", "return spray", "stow")
    assert "Water returned to header for 6 J" in lift and "276 J at #900" in lift
    again = play("ridge", "advance 1", "equip", "return spray", "stow", "strip grip", "cancel cuff")
    assert "Cross wrap 55" in again and "header 1073 mL, basin 0 mL" in again and "276 J at #900" in again
    remote = play("remote", "river", *route[1:7], "fill high", "advance 1", "strip grip")
    assert "Use a surveyed millbank or cascade journal" in remote and "at wheel stand" not in remote
    low = play("mill", "millbank", *route[1:4], "gather 102", *route[5:], "refit grip")
    assert "2.98564 kPa" in low and "4 J load" in low and "shaft 102" in low
    safe = play("early", *route[:10], "cross wrap", *route[10:], "refit grip")
    assert "596 J in 41" in safe and "Sound." in safe and "1 verified" in safe
    play("away", *route)
    back = play("away", "cancel cuff", "equip", "stow")
    assert "Walking staff ready" in back and "596 J at #900" in back and "basin 50 mL" in back
    print("PASS cold Rainproof · cascade, mill, preventative wrap, frozen scope, cancellation and lamp")
