"""Fresh processes along the generated cascade and at the disconnected wheel."""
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

    def unchanged(*lines):
        before = (temp/"race").read_bytes()
        out = play("race", *lines)
        assert before == (temp/"race").read_bytes(), out[-1200:]
        return out

    assert "No measured cascade" in play("low", "millbank", "falls")
    assert "Follow the bank" in play("race", "cascade", "north", "sight lip")
    assert "You 0,100" in unchanged("falls", "sight tail", "sight lip", "prove wheel")
    left = unchanged("scout left")
    assert "52 wet · 137 uneven" in left and "relief 26 cm" in left, left[-900:]
    visit = play("race", "south", "west", "west", "scout right")
    assert "Ground screen passed" in visit and "inlet 296 cm" in visit, visit[-900:]
    cold = unchanged("scout right", "prove wheel")
    assert "you -200,0" in cold and "No placement" in cold, cold[-900:]
    play("race", "east", "east", "north")
    down = play("race", "south", *(["east"]*9), *(["north"]*6), "sight tail")
    assert "4041 mm fall · 1073 mL · 42.5216 J gross" in down, down[-900:]
    assert "You 900,600" in unchanged("falls", "prove wheel", "fit wheel")
    play("race", *(["south"]*6), *(["west"]*9), "inspect", "sketch", "fit wheel", "brake")
    assert "Cell 0 J" in unchanged("prove wheel", "falls")
    play("race", "release brake", "disconnect probe")
    unchanged("prove wheel")
    play("race", "attach probe")
    paid = play("race", "prove wheel", "falls")
    assert "1073 mL downstream · 21.6 J to cell" in paid and "12.4 J generator loss" in paid, paid[-900:]
    assert "Cell 21.6 J" in unchanged("prove wheel", "falls", "runner2 1 8 1073 4041")
    # Two alternative continuations from a copy of this exact checkpoint.
    shutil.copyfile(temp/"race", temp/"sound")
    bell = play("sound", "advance 1", "bell", "falls")
    assert "Cell 11.6 J" in bell, bell[-900:]
    live = play("race", "lay pair", "advance 1", "falls")
    assert "Cell 9.9871 J · lamp 11.2383 J" in live, live[-900:]
    dark = play("race", "advance 2", "falls")
    assert "Cell 0 J · lamp 20.9032 J · heat 13.0968 J" in dark, dark[-900:]
    assert "20.9032 J" in unchanged("prove wheel", "falls")
    again = play("race", "unplug line", "west", "west", "scout right")
    assert "Overlaps the installed practice mill" in again, again[-1000:]
    back = unchanged("scout right", "falls")
    assert "1073 mL returned at reach 8" in back and "Cell 0 J · lamp 20.9032 J" in back, back[-1000:]
    print("PASS 378 bank candidates, dry return, overlap, no placement and no duplicate energy")
    print("PASS two dry stances, interrupted workshop, brake, disconnected sensor, 1073 mL return, lamp and bell branches.")
