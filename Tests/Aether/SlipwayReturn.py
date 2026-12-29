"""Exercise interrupted fabrication with the production terminal. Linux, C++20."""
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

    def run(commands, denied=False):
        previous = journal.read_bytes() if journal.exists() else None
        seq = ["resume" if previous else "awakening", *commands, "save", "quit", ""]
        result = subprocess.run([exe, journal], text=True, capture_output=True,
                                input="\n".join(seq), check=True)
        text = result.stdout
        assert "> Saved" in text and text.count("Refused:")==int(denied), (commands, text)
        if denied:
            assert previous == journal.read_bytes()
        return text.split("> Saved")[-1]

    for cut, width, depth in (("light",710,275),("stout",690,265)):
        journal = Path(folder) / cut
        run(["bank","inspect","sketch","recover","gather 101","assemble"])
        run(["survey log"])
        run(["survey log"], True)
        run(["sling log"])
        run(["saw billet"], True)
        run(["return log"])
        run(["sling log"])
        run(["land log"])
        run(["saw billet"])
        run(["land log"], True)
        run(["carve "+cut])
        run(["carve light"], True)
        summary = run(["shape rudder"])
        # Independent integral of the two solid ends and open central section.
        wet = (2*100*450*300 + 4400*(750*300-width*depth))*600//1_000_000
        assert f"hull {wet} g" in summary
        remainder = 2100000 - wet - 44436 - 936 - 4373
        assert f"rack remnants {remainder} g" in summary
        run(["rig deck"], True)
        run(["ridge hull"])
        run(["shape rudder"], True)
        run(["load"], True)
        # Select a real yaw and thrust combination. Release the controls
        # and come to rest without resetting the rig supply.
        landed = run(["board deck 80","launch ship","spread sail","free yaw","turn starboard",
                      "breeze 200 0","nose down","advance 2","trim level","approach",
                      "advance 12","leave deck"])
        assert "landed" in landed and "0 kg aboard" in landed and "deck (0,0)" not in landed
        run(["pack hull"], True)
        for _ in range(4):
            state = run(["haul home"])
            if "deck (0,0)" in state:
                break
        assert "deck (0,0)" in state
        packed = run(["pack hull"])
        assert f"rack remnants {remainder} g" in packed
        run(["pack hull"], True)
        rerig = run(["rig hull"])
        charge = landed.split(" | rig ")[-1].split(",")[0]
        assert charge.endswith(" J") and " | rig "+charge+"," in rerig
        run(["pack hull"])
        run(["natural"])
        run(["survey log"], True)
        print("PASS cold slipway", cut, wet, "g + rudder 936 g",
              remainder, "g remnants, 48809 g losses, retained", charge)
