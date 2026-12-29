"""Cold command boundaries against the ordinary shore terminal, without UE."""
import argparse
from pathlib import Path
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
with tempfile.TemporaryDirectory() as directory:
    work = Path(directory)
    exe = work / "play"
    flags = ["-std=c++20", "-Wall", "-Wextra", "-Werror", "-DTUL_PORTABLE_HYDROLOGY=1"]
    if args.sanitize:
        flags.extend(["-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-no-pie"])
    subprocess.run([compiler, *flags, "-I", src, src/"Aether/FirstLight.cpp",
                    root/"Tests/Aether/Walk.cpp", "-o", exe], check=True)

    def step(*commands, expect="", denied=False):
        original = journal.read_bytes() if journal.exists() else None
        lines = ["resume" if original else "awakening", *commands, "save", "quit", ""]
        response = subprocess.run([exe, journal, "--shore"], input="\n".join(lines),
                                  text=True, capture_output=True, check=True)
        out = response.stdout
        assert "> Saved" in out and expect in out, (commands, out)
        assert out.count("Refused:") == int(denied), (commands, out)
        if denied:
            assert original == journal.read_bytes(), commands

    for mode in ("crane", "courier"):
        for timber in (101, 102):
            journal = work / f"{mode}-{timber}"
            step("inspect", "sketch", "recover", f"gather {203-timber}", "assemble",
                 "fit wheel", "equip", "feed", "advance 14", "stow", expect="bench 200 J")
            step(f"mount {mode} {timber}", denied=True)
            step(f"gather {timber}")
            if mode == "crane":
                step("bank soil")
                step(f"mount {mode} {timber}", denied=True)
                step("bank soil")
            step(f"mount {mode} {timber}", expect=f"{mode} #{timber} home empty")
            step("sling parcel", expect="carrying #307")
            step("unlash", denied=True)
            step("unknown sky", "cross span", denied=True)
            step("cross span", expect="3 s to latch")
            step("natural", denied=True)
            step("advance 1", expect="2 s to latch")
            step("catch spar", expect="home carrying")
            step("receive parcel", expect="home empty")
            step("sling parcel")
            step("cross span")
            step("advance 2", expect="1 s to latch")
            step("receive parcel", denied=True)
            step("advance 1", expect="far carrying")
            step("receive parcel", expect="far empty")
            step("receive parcel", denied=True)
            step("cross span")
            step("advance 3", expect="home empty")
            remaining = 200-20-2*7-3 if mode == "crane" else 200-2*14-11
            step("unlash", expect=f"bench {remaining} J")
            step("unlash", denied=True)
            step("disassemble")
            step(f"gather {timber}", "assemble", expect=f"cherry #{timber} stowed")
            step(f"mount {mode} {timber}", denied=True)
            print("PASS cold", mode, timber, remaining, "J")
