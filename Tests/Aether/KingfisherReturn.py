"""A fresh walking process per visit, on two local Coast falls."""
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

        upper=start=="cascade"
        bell=5 if upper else 1
        paid=60 if upper else 5
        study=run("inspect","sketch","recover","gather 101","assemble","fit wheel","fill header",
                  "equip","advance 1","pulse slow","advance 1","pulse even","advance 1",
                  "pulse quick","sketch "+band,"advance 1","book","spire spray","stow","advance 4")
        assert "Kingfisher" in study and "592 J at #900" in study and "basin 400 mL" in study,study
        saved=journal.read_bytes()
        blocked=run("book","return spray","fan spray","book")
        assert "6 s remaining" in blocked and "Refused" in blocked and saved==journal.read_bytes(),blocked
        strike=run("advance 6","ring cup","ring cup","book")
        for item in (f"bell {bell} s",f"struck {bell} J","basin 1000 mL",f"header {initial-1000} mL"):
            assert item in strike,strike
        recovered=run("advance 5","equip",*(["return spray","advance 1"]*5),"stow","book")
        assert f"pump paid {paid} J" in recovered and f"{592-paid} J at #900" in recovered,recovered
        assert f"header {initial} mL, basin 0 mL" in recovered,recovered
        run("equip","return spray","stow")
        # A second pump must not debit the staff or create water.
        check=run("book","return spray")
        assert f"{592-paid} J at #900" in check and f"pump paid {paid} J" in check,check
        garden=run("equip","dew stitch","advance 1","fan spray","stow","advance 10","book")
        assert "shoot 12 cm³" in garden and "roots 100 mL" in garden,garden
        assert ("basin 800 mL" if upper else "basin 2000 mL") in garden,garden
        assert ("below lip" not in garden if upper else "below lip" in garden),garden
        print("PASS",start,"4 s cold spray, bell",bell,"s, 1 L recovered for",paid,"J, garden and fan")
        if upper:
            # A second upper outing. Protect Afterrain's lens while both
            # timed consumers run, then spend that last dose exactly once.
            journal=Path(folder)/"guide"
            chart=run("inspect","sketch","recover","gather 101","assemble","fit wheel","fill header",
                      "equip","advance 1","pulse slow","advance 1","pulse even","advance 1",
                      "pulse quick","sketch slow",*(["east","east","mark path"]*3),*(["west"]*6),
                      "light","aim","cast","steer","bind","open path","spire spray","stow","advance 5")
            assert "lens 100 mL" in chart and "basin 500 mL" in chart and "270 J (45 s)" in chart,chart
            low=run("advance 5","book")
            assert "header 173 mL, basin 900 mL" in low and "240 J (40 s)" in low,low
            roots=run("equip","spire spray","pour path","pour path","stow","book")
            assert "header 73 mL, basin 900 mL" in roots and "roots 100 mL" in roots,roots
            assert "279 J at #900" in roots and "shoot 12 cm³" in roots,roots
            print("PASS returning lamp 240 J, 900 mL caught, 100 mL roots, 73 mL held upstream")
