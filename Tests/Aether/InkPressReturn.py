"""Fresh processes for the two finite practice lots, blocked work and exposure."""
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
        result = subprocess.run([exe, journal], text=True, capture_output=True, check=True,
                                input="\n".join([*start, *lines, "save", "quit", ""]), timeout=45)
        assert "Saved" in result.stdout, result.stdout[-1000:]
        return result.stdout

    route = (tests/"InkPress.txt").read_text().splitlines()
    partial = play("mill", *route[:11], "folio")
    assert "grind 8/16 J" in partial and "590 J at #900" in partial
    before = (temp/"mill").read_bytes()
    locked = play("mill", "grind fast", "mix", "release ink", "folio")
    assert locked.count("Refused:")==3 and (temp/"mill").read_bytes()==before
    mixed = play("mill", *route[11:16])
    assert "cup 13 g · stored 8 J" in mixed and "570 J at #900" in mixed
    first = play("mill", *route[16:18])
    assert "8/8 s · The crescent over the wheel" in first
    both = play("mill", *route[18:])
    assert "0/8 s · The crescent over the wheel" in both and "8/16 s · A second moon below" in both
    assert "530 J at #900" in both and "Paper 26 g · residue 2 g" in both
    before = (temp/"mill").read_bytes()
    denied = play("mill", "reserve ink", "print ink", "guide ink", "mix")
    assert denied.count("Refused:")==4 and (temp/"mill").read_bytes()==before
    play("mill", "close folio", "note A new margin")
    pause = play("mill", "advance 3600", "folio")
    assert "8/16 s · A second moon below" in pause
    play("mill", "open folio", "advance 8")
    spent = play("mill", "folio")
    assert "0/16 s · A second moon below" in spent and "24 J light emitted" in spent
    cancel = play("release", *route[:10], "release ink", "folio")
    assert "600 J at #900" in cancel
    guided = play("release", "ink1 short", *route[20:27], "advance 1", "guide ink", "folio")
    assert "8/8 s · The crescent over the wheel" in guided and "570 J at #900" in guided
    ordinary = play("natural", "reserve ink", "ink1 long")
    assert ordinary.count("Refused:")==2
    shore = subprocess.run([exe, temp/"bank", "--shore"], text=True, capture_output=True, check=True,
                           input="\n".join([*route[:10], "stow", "save", "quit", ""]), timeout=45)
    assert "Unavailable in this world" in shore.stdout and "600 J at #900" in shore.stdout and "Saved" in shore.stdout
    print("PASS cold clamp, exposure, no third lot, covered pause, readable spent notes, guided parity and shore exclusion")
    # Every interruption boundary must converge to the uninterrupted journal.
    full = play("continuous", *route)
    assert "Refused:" not in full
    for command in route:
        step = play("interrupted", command)
        assert "Refused:" not in step, (command, step[-500:])
    assert (temp/"continuous").read_bytes()==(temp/"interrupted").read_bytes()
    assert "8/16 s · A second moon below" in step and "530 J at #900" in step
    # The older tray and new mill cannot both use lot 420.
    older = play("shared", *route[:8], "mix", "reserve ink", "expose", "write", "advance 8")
    assert older.count("Refused:")==1
    newer = play("shared", *route[18:])
    assert "Lot 424" in newer and "Lot 420" not in newer and "550 J at #900" in newer
    assert "Paper 26 g · residue 2 g" in newer
    print("PASS 34 separate commands converge byte-for-byte, shared legacy tray and mill consume each lot once")
