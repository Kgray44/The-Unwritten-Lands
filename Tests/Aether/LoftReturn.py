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
    model = Path(folder) / "FirstLight.o"
    subprocess.run([compiler, *flags, "-I", src, "-c", src/"Aether/FirstLight.cpp",
                    "-o", model], check=True)
    for name in ("LiftControls", "Walk"):
        subprocess.run([compiler, *flags, "-I", src, model, root/f"Tests/Aether/{name}.cpp",
                        "-o", exe], check=True)
        if name == "LiftControls":
            subprocess.run([exe], check=True)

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

    journal = Path(folder) / "loft"
    run(["bank", "inspect", "sketch", "recover", "gather 101", "assemble"])
    run(["loft log"])
    run(["survey log"], True)
    for i in range(2):
        run(["clamp blank"])
        run(["release blank"])
        run(["clamp blank"])
        state = run(["turn form"])
        assert "80/160 J" in state
        run(["release blank"], True)
        state = run(["turn form"])
        assert f"{i+1}/2 forms" in state
    # Independent blank mass ratio from the two measured radii.
    form = 1000 * 45**2 // 50**2
    kit = 6800 + 2*(form+500) + 2580
    assert kit == 12000 and f"shavings {2*(1000-form)} g" in state
    assert "crank 400 J" in state and "belt heat 80 J" in state
    run(["turn form"], True)
    run(["wind port"])
    run(["reverse starboard"])
    assert "opposed fields" in run(["lace sail"])
    run(["prove coils"], True)
    assert "600 J at #900" in run(["swap leads"])
    proof = run(["prove coils"])
    assert "590 J at #900" in proof and "cable heat 2.5 J" in proof and "brake 7.5 J" in proof
    run(["prove coils"], True)
    for step in ["sling log", "land log", "saw billet", "carve light", "shape rudder", "ridge hull"]:
        run([step])
    run(["retire kit"], True)
    landed = run(["board deck 80", "launch ship", "spread sail", "nose down", "advance 2",
                  "trim level", "approach", "advance 8", "leave deck"])
    assert "107.676 kg" in landed and "rig 1265 J" in landed
    run(["haul home"])
    run(["pack hull"])
    run(["retire kit"])
    run(["retire kit"], True)
    run(["rig hull"], True)
    for action in ["wind port", "wind starboard", "lace sail", "prove coils", "rig hull"]:
        refit = run([action])
    assert "580 J at #900" in refit and "rig 1265 J" in refit and "5 J · brake 15 J" in refit
    assert "rig 1345 J" in run(["charge rig", "advance 10"])
    print("PASS cold lift kit, 12380 g accounted, opposed lead correction, reproof and recharge to 1345 J")

    # Same terminal in shore mode. The survey is read-only, including
    # rejection paths. It cannot import private bank inventory or a grant.
    park = Path(folder) / "coast"
    def coast(commands):
        return subprocess.run([exe, park, "--shore"], input="\n".join([*commands, "save", "quit", ""]),
                              text=True, capture_output=True, check=True).stdout
    assert "> Saved" in coast(["river", "inspect", "sketch"])
    previous = park.read_bytes()
    reading = coast(["resume", "survey berth -252 -228", "survey berth -248 -240",
                     "survey berth 508 508", "survey berth -509 0", "loft log"])
    for cue in ["Dry 4.8 m sample", "Over 23 cm", "Water under", "two whole metres",
                "Unavailable in this world", "> Saved"]:
        assert cue in reading, reading
    assert previous == park.read_bytes()
    print("PASS Coast dry, slope, water, bounds, no grant and byte-identical shore journal")
