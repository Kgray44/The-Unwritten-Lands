"""Charge core 41 while keeping the household lamp lit across process boundaries."""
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

    route = (tests/"TwinLoad.txt").read_text().splitlines()
    start = play("home", *route)
    assert "Refused" not in start and "550 J · cell 64.8 J" in start, start[-1200:]
    def denied(*lines):
        original = (temp/"home").read_bytes()
        out = play("home", *lines)
        assert original == (temp/"home").read_bytes(), out[-1000:]
        return out

    assert "Next second · core +7 J" in denied("regulator", "equip", "uncouple", "dock pair")
    for book in ("shade","fault","old"):
        shutil.copyfile(temp/"home", temp/book)
    test = play("home","turn coil","regulator","advance 1","trace trigger","regulator")
    assert "cell to lamp + core" in test and "3 J core + 10.9394 J lamp + 7.15808 J heat" in test, test[-1300:]
    back = play("home","align coil","advance 1","regulator")
    assert "560 J · cell 22.6051 J" in back, back[-1000:]
    live = play("home","trim coil","advance 1","regulator")
    assert "563 J" in live and "13 J core" in live, live[-1200:]
    end = play("home","release pair","unplug line","equip","stow","pack")
    assert "563 J at #900" in end and "Refused" not in end, end[-1200:]
    denied("release pair","uncouple")
    shade = play("shade","open lamp","advance 1","regulator")
    assert "7 J core + 0 J lamp" in shade, shade[-1000:]
    release = play("shade","advance 1","release pair","pack")
    assert "564 J at #900" in release and "Pair recovered" in release, release[-1000:]
    blocked = play("fault","disconnect probe","advance 1","regulator")
    assert "Probe unavailable" in blocked and "550 J" in blocked and "11.2383 J lamp" in blocked, blocked[-1000:]
    resume = play("fault","attach probe","advance 1","regulator")
    assert "557 J" in resume, resume[-900:]
    play("old","natural")
    ordinary = play("old","awakening","regulator","pack")
    assert "550 J at #900" in ordinary and "Mill regulator ·" not in ordinary, ordinary[-1000:]
    print("PASS cold shared circuit, alignment heat, trim, isolated charge, failed sensor, recovery and Natural")
