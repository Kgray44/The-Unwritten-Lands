"""Rebuild the actual walking terminal. One process per outing boundary."""
from pathlib import Path
import argparse
import shutil
import subprocess
import tempfile

parser = argparse.ArgumentParser()
parser.add_argument("--sanitize", action="store_true")
args = parser.parse_args()
root = Path(__file__).resolve().parents[2]
src = root / "Source/UnwrittenLands"
compiler = shutil.which("g++") or shutil.which("clang++")
if not compiler:
    raise SystemExit("Install a C++20 compiler.")
with tempfile.TemporaryDirectory() as folder:
    exe = Path(folder) / "terminal"
    flags = ["-std=c++20", "-Wall", "-Wextra", "-Werror", "-DTUL_PORTABLE_HYDROLOGY=1"]
    if args.sanitize:
        flags.extend(["-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-no-pie"])
    subprocess.run([compiler,*flags,"-I",src,src/"Aether/FirstLight.cpp",root/"Tests/Aether/Walk.cpp",
                    "-o",exe],check=True)
    for start,band,initial in (("millbank","even",13501),("cascade","slow",1073)):
        journal=Path(folder)/start

        def run(*steps):
            seq=["resume" if journal.exists() else start,*steps,"save","quit",""]
            result=subprocess.run([exe,journal,"--shore"],capture_output=True,text=True,
                                  input="\n".join(seq),check=True)
            assert "Saved" in result.stdout,result.stdout
            return result.stdout

        study=run("inspect","sketch","recover","gather 101","assemble","fit wheel","fill header",
                  "equip","advance 1","pulse slow","advance 1","pulse even","advance 1",
                  "pulse quick","sketch "+band,"advance 1","stow","book")
        assert "594 J at #900" in study and "Afterrain" in study,study
        original=journal.read_bytes()
        check=run("map","mark path","petal1 200 0 0","open path")
        assert journal.read_bytes()==original and "Refused" in check,check
        walk=run("equip","north","north","south",*(["east","east","mark path"]*3),
                 "open path","book",*(["west"]*6),"light","aim","cast","steer","bind","open path",
                 "stow","advance 5","book")
        for expected in ("Water, cliff","3 of 8 petals","harebell","Walk back to the brass","285 J at #900",
                         "270 J (45 s)","guide 5 J","✦ 1"):
            assert expected in walk,(start,expected,walk[-2000:])
        active=journal.read_bytes()
        back=run("book","map","map","erase path","dew stitch")
        assert journal.read_bytes()==active and "270 J (45 s)" in back,back
        grown=run("equip","pour path","pour path","advance 1","stow","book")
        for expected in ("281 J at #900","shoot 12 cm³","265 J (53 s)",f"Header {initial-100} mL",
                         "roots 100 mL","3 of 8 petals"):
            assert expected in grown,grown
        evening=run("equip","open path","stow","advance 44","book")
        assert "1 J (" in evening and "guide 44 J" in evening,evening
        dark=run("advance 1","book","close path","erase path","unbind","natural")
        assert "0 J (0 s)" in dark and "Natural" in dark and "✦" not in dark,dark
        reset=run("awakening","book")
        assert "0 of 8 petals" in reset and "roots 100 mL" in reset and "281 J at #900" in reset,reset
        print("PASS",start,"paid path, 270 J cold, 100 mL roots, 265 J relit, 44 J guide, erased without refund")
