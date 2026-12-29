"""Generated Coast mill. Drive one production terminal process per journal boundary."""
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
    subprocess.run([compiler, *flags, "-I", src, src/"Aether/FirstLight.cpp",
                    root/"Tests/Aether/Walk.cpp", "-o", exe], check=True)
    journal = Path(folder)/"mill"
    def run(*commands):
        seq = ["resume" if journal.exists() else "millbank", *commands, "save", "quit", ""]
        result = subprocess.run([exe, journal, "--shore"], text=True, capture_output=True,
                                input="\n".join(seq), check=True)
        assert "Saved" in result.stdout, result.stdout
        return result.stdout

    first = run("inspect","sketch","recover","gather 101","assemble","fit wheel","equip",
                "feed","advance 14","stow","gather 102","mount courier 102","detach core",
                "sling core","cross span","advance 1","book")
    assert "400 J at #53" in first and "189 J" in first, first
    partial = journal.read_bytes()
    blocked = run("unknown sky","run stream","fill high","fill header","drive mill","hold post")
    assert blocked.count("Wait for touchdown")==5 and partial==journal.read_bytes(), blocked
    hold = run("advance 1","lower core","sling core","cross span","book")
    assert "Caught at source" in hold and "Dry support" in hold and "1 catch" in hold, hold
    mill = run("calm","cross span","advance 3","dock core","run stream","advance 1","charge dock","book")
    assert "13501 mL returned. 34 J to generator." in mill and "408 J at #48" in mill, mill
    saved = journal.read_bytes()
    denied = run("dock core","charge dock","seat core","unlash")
    assert saved == journal.read_bytes(), denied
    home = run("sling core","cross span","advance 3","dock core","seat core","unlash","book")
    cold = run("book")
    for text in (home,cold):
        for expected in ("bench 167 J","408 J at #900","cell 11.6 J","heat 14.4 J",
                         "2 crystal landings","1 catch","8 J delivered","2 J charger heat"):
            assert expected in text, text
    light = run("equip","light","aim","cast","steer","bind","stow","advance 20")
    assert "200 J (40 s)" in light, light
    evening = run("book")
    assert "200 J (40 s)" in evening and "408 J at #900" not in evening, evening
    spent = run("advance 40","unbind","book")
    assert "socket free" in spent and "2 crystal landings" in spent, spent
    site, data = journal.read_bytes().split(b"\n",1)
    fields = site.split()
    fields[3] = str(int(fields[3])+1).encode()
    changed = b" ".join(fields)+b"\n"+data
    journal.write_bytes(changed)
    mismatch = subprocess.run([exe,journal,"--shore"],input="resume\nsave\nquit\n",
                              text=True,capture_output=True)
    assert mismatch.returncode == 1 and journal.read_bytes() == changed, mismatch
    print("PASS Coast site, weather catch, retry, 13501 mL returned, 408 J core, 167 J bench, 11.6 J cell, 14.4 J heat, mismatched bank preserved")
