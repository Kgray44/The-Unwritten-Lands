"""Restore an authored image using only the prior process journal."""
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
    for start,first in (("millbank",15),("cascade",14)):
        journal=Path(folder)/start

        def run(*steps):
            seq=["resume" if journal.exists() else start,*steps,"save","quit",""]
            result=subprocess.run([exe,journal,"--shore"],capture_output=True,text=True,
                                  input="\n".join(seq),check=True)
            assert "Saved" in result.stdout,result.stdout
            return result.stdout

        launch=run("inspect","sketch","recover","gather 101","assemble","equip","north",
                   "sound pool","star 2","star 4","star 6","star 8","ripple","advance 1",
                   "light pool","stow","advance 5","book")
        for token in (f"1 [{first}]", "core #41 497 J", "75 J held", "25 J emitted", "✦", "pool #10"):
            assert token in launch,(token,launch)
        frozen=journal.read_bytes()
        viewed=run("book","map","sky1 fold pool","fold pool","star 8","clear pool","book")
        assert "Refused" in viewed and "75 J held" in viewed and journal.read_bytes()==frozen,viewed
        back=run("equip","fold pool","north","book","fold pool","fold pool","star 8","ripple",
                 "light pool","stow","book")
        for token in ("Return to your sounding place","70 J held","567 J at #900","507 J at #900","60 J held"):
            assert token in back,(token,back)
        lantern=run("equip","light","aim","cast","steer","bind","stow","advance 19","book")
        assert "205 J (41 s)" in lantern and "3 J held" in lantern and "207 J at #900" in lantern,lantern
        last=run("equip","north","fold pool","book","clear pool","stow","south","unbind","natural")
        assert "60 J emitted" in last and "Pool cleared" in last and "402 J at #900" in last,last
        reset=run("awakening","book")
        assert "Poolglass #" not in reset and "402 J at #900" in reset,reset
        print("PASS",start,"pool 10, 75 J overnight, 70 J recovered, redrawn stars, final 402 J")

        # Two distant bends. Carry only the drawing between independent journals.
        journal=Path(folder)/(start+"-bend")
        bend="NEENEENEE" if start=="millbank" else "NENEENEEN"
        steps=[{"N":"north","E":"east"}[d] for d in bend]
        launch=run("inspect","sketch","recover","gather 101","assemble","equip",*steps,
                   "sound pool","stars1 r2468","advance 1","light pool","stow","advance 5")
        assert "75 J held" in launch or "75 J, 25 J emitted" in launch,launch
        private=journal.read_bytes()
        emit=subprocess.run([exe,journal,"--shore"],input="resume\nshare pool\nquit\n",
                            text=True,check=True,capture_output=True).stdout
        assert emit.split("> ")[-2].strip()=="stars1 r2468" and journal.read_bytes()==private,emit
        expected="6 m E, 3 m N" if start=="millbank" else "5 m E, 4 m N"
        back=run("equip",*steps,"book","fold pool","stow")
        assert expected in back and "30 J held" in back and "527 J at #900" in back,back
        if start=="millbank":
            shape=emit.split("> ")[-2].strip()
        else:
            journal=Path(folder)/"clipped"
            fail=run("inspect","sketch","recover","gather 101","assemble","equip",
                     "north","east","east","east","sound pool","stars1 s123",shape,
                     "star 9","advance 1","light pool","stow","book")
            assert "shape extends beyond" in fail and "stars1 s123" in fail and "537 J at #900" in fail,fail
        print("PASS",start,bend,"private shape, 30 J recovered after walking back")
