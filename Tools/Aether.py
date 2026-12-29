"""Offline C++20 practice. No Unreal, Foundry or profile access."""
import argparse
import pathlib
import shutil
import subprocess
import tempfile
import sys

root = pathlib.Path(__file__).resolve().parents[1]
src = root / "Source/UnwrittenLands"
parser = argparse.ArgumentParser()
parser.add_argument("--play", type=pathlib.Path, metavar="JOURNAL")
parser.add_argument("--shore", action="store_true", help="Use a measured shore fixture with --play")
parser.add_argument("--sanitize", action="store_true")
parser.add_argument("--candidate", action="store_true", help="Enable the pinned draft adapters in Candidate.py")
parser.add_argument("--crew", type=pathlib.Path, metavar="SOCKET", help="Linux local pilot with --play JOURNAL")
args = parser.parse_args()
if args.crew and (not sys.platform.startswith("linux") or not args.play):
    parser.error("--crew SOCKET requires Linux and --play JOURNAL")
if args.shore and not args.play:
    parser.error("--shore needs --play JOURNAL")
compiler = shutil.which("g++") or shutil.which("clang++")
if not compiler:
    raise SystemExit("Install a C++20 compiler (g++ or clang++).")
flags = ["-std=c++20", "-DTUL_PORTABLE_HYDROLOGY=1", "-Wall", "-Wextra", "-Werror", "-I", src]
if args.sanitize:
    flags += ["-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-no-pie"]
with tempfile.TemporaryDirectory() as tmp:
    folder = pathlib.Path(tmp)
    journal = folder / "light"
    names = ["MillLedge", "InkPress", "ReturnGuard", "Nightwatch", "Cuff", "TwinLoad", "FallLine", "FirstSteps", "Ribbons", "Wayfold", "Sunprint", "Rainwright", "SpellScore", "Swallow", "Poolglass", "Kingfisher", "Afterrain", "FallStudy", "CoreJourney", "LiftShop", "Slipway", "SlipwayLoads", "Spar", "TerrainSweep", "Ridge","LoadEnvelope","SailSweep", "Altitude", "FreeFlight", "Checks", "DeckSafety", "Canopy", "Bow", "Deck", "Harness", "Trail", "Berth", "Cabin", "Pilot", "Garden", "Run", "Water", "Channel", "Sail", "Workshop", "Incline", "Carrier", "Works", "Orbit", "Leads", "Cherry", "Reach", "Custody", "Manuscript", "Receiver", "Weather", "Mooring", "Coupon", "Observatory", "Keepsake", "Field", "Outing", "Wing"]
    if args.candidate:
        flags.extend(["-DAETHER_WITH_BANK_GATHER=1", "-DAETHER_WITH_COMPASS=1", "-DAETHER_WITH_BEAM=1"])
        names.append("Compass")
    model = folder / "FirstLight.o"
    subprocess.run([compiler, *flags, "-c", src / "Aether/FirstLight.cpp", "-o", model], check=True)
    if args.crew:
        crew = folder / "Crew"
        subprocess.run([compiler, *flags, model, root / "Tests/Aether/Crew.cpp", "-o", crew], check=True)
        raise SystemExit(subprocess.call([crew, args.crew, args.play] + (["--shore"] if args.shore else [])))
    for name in (["Walk"] if args.play else [*names, "Walk"]):
        exe = folder / name
        subprocess.run([compiler, *flags, model,
                        root / f"Tests/Aether/{name}.cpp", "-o", exe], check=True)
        if name in ("InkPress", "ReturnGuard", "Nightwatch", "Cuff", "TwinLoad", "FallLine", "FirstSteps", "Ribbons", "Wayfold", "Sunprint", "Rainwright", "SpellScore", "Swallow", "Poolglass", "Kingfisher", "Afterrain", "FallStudy", "CoreJourney", "Slipway", "Spar", "Ridge","Altitude", "Bow", "Deck", "Harness", "Trail", "Berth", "Cabin", "Pilot", "Garden", "Run", "Water", "Channel", "Workshop", "Reach", "Cherry", "Leads", "Works", "Incline"):
            for phase in ("write", "read"):
                subprocess.run([exe, phase, folder / "world"], check=True)
        if name != "Walk":
            subprocess.run([exe], check=True)
    if args.play:
        raise SystemExit(subprocess.call([exe, args.play] + (["--shore"] if args.shore else [])))
    if sys.platform.startswith("linux"):
        crew = folder / "Crew"
        subprocess.run([compiler, *flags, model, root / "Tests/Aether/Crew.cpp", "-o", crew], check=True)
        subprocess.run([sys.executable, root / "Tests/Aether/Passengers.py", crew], check=True, timeout=30)
    for steps, expected in [
        ("awakening inspect sketch recover gather_101 keep_101 release_101 choose_101 assemble equip light aim cast "
         "invite accept revoke steer bind stow advance_20 save quit", "200 J"),
        ("resume advance_40 unbind lay_pair crank crank crank advance_1 save quit", "lead 301 cm"),
        ("resume trace_trigger trace_hold advance_200 trace_live quit", "* cell to lamp"),
        ("resume advance_200 unplug_line couple crank uncouple save quit", "317 J at #900"),
    ]:
        result = subprocess.run([exe, folder / "shore", "--shore"], text=True, check=True, capture_output=True,
                                input=steps.replace(" ", "\n").replace("_", " ")+"\n")
        if expected not in result.stdout or "Refused" in result.stdout:
            raise SystemExit(result.stdout)
        print("PASS shore", expected)
    for steps, expected in [
        ("river inspect sketch recover gather_101 assemble fit_wheel stream_survey run_stream save quit", "13501 mL returned"),
        ("resume run_stream stream_survey quit", "27002 mL returned so far"),
    ]:
        result = subprocess.run([exe, folder / "river", "--shore"], text=True, check=True, capture_output=True,
                                input=steps.replace(" ", "\n").replace("_", " ")+"\n")
        if expected not in result.stdout or "Refused" in result.stdout:
            raise SystemExit(result.stdout)
        print("PASS stream", expected)
    for steps, expected in [
        ("river inspect sketch recover gather_101 assemble fit_wheel fill_header link_mill drive_mill water_garden works isolate_mill save quit", "roots 100 mL"),
        ("resume link_mill drive_mill isolate_mill save quit", "header 3501 mL"),
        ("resume works quit", "basin 9600 mL"),
    ]:
        result = subprocess.run([exe, folder / "mill", "--shore"], text=True, check=True, capture_output=True,
                                input=steps.replace(" ", "\n").replace("_", " ")+"\n")
        if expected not in result.stdout or "Refused" in result.stdout or "Original kept" in result.stdout:
            raise SystemExit(result.stdout)
        print("PASS installation", expected)
    # Run the same installed assembly from the upper intake through
    # switch isolation to the staff, then load only the paired journal.
    climbing = ("river inspect sketch recover gather_101 assemble equip fit_wheel feed advance_1 stow "
                "link_mill fill_high " + ("fill_high " * 6 + "drive_mill ") * 6 +
                "stream_survey isolate_mill fit_cradle hold_post save quit")
    for steps, expected in [(climbing, ("5207 mm fall", "8 J to staff", "Saved")),
                            ("resume works quit", ("Restored installation 57 pack 1.076", "593 J", "header 821 mL"))]:
        result = subprocess.run([exe, folder / "high", "--shore"], text=True, check=True, capture_output=True,
                                input=steps.replace(" ", "\n").replace("_", " ")+"\n")
        if any(word not in result.stdout for word in expected) or "Refused" in result.stdout:
            raise SystemExit(result.stdout)
        print("PASS high intake", *expected)
    for steps, expected in [
        ("awakening prepared equip light aim cast steer bind advance_20 save quit", "binding 8 200 J"),
        ("resume advance_39", "binding 8 5 J"),
        ("resume advance_40", "binding 8 0 J"),
        ("resume stow gift_staff advance_5 save quit", "Sera holds staff"),
        ("resume sera_return_staff unbind disassemble", "core #41 475 J at #9"),
    ]:
        result = subprocess.run([exe, journal], text=True, check=True, capture_output=True,
                                input=steps.replace(" ", "\n").replace("_", " ")+"\n")
        if expected not in result.stdout or "Refused" in result.stdout:
            raise SystemExit(result.stdout)
        print("PASS", expected)
    def shore_walk(name, steps):
        result = subprocess.run([exe, folder / name, "--shore"], text=True, check=True, capture_output=True,
                                input="\n".join(steps + ["quit"]) + "\n")
        if "Refused" in result.stdout:
            raise SystemExit(result.stdout)
        return result.stdout

    start = ["awakening", "inspect", "sketch"]
    author = shore_walk("author", start + ["inscribe Gold 4 30", "edit East 10 4 -1", "note Secret", "share"])
    leaf = next(line[2:] for line in author.splitlines() if line.startswith("> leaf1 "))
    if leaf != "leaf1 Gold 4 30 East 10 4 -1":
        raise SystemExit("Unexpected shared edition")
    shore_walk("reader", start + ["learn " + leaf, "save"])
    copy = shore_walk("reader", ["resume", "recall 1", "book"])
    if "Gold v2" not in copy or "East v2" not in copy or "Secret" in copy:
        raise SystemExit(copy)
    print("PASS separate author and reader, cold edition recovery")
    shore_walk("race", start + ["recover", "gather 101", "assemble", "fit wheel", "equip",
                                 "feed", "advance 14", "bank soil", "pump", "stow", "save"])
    race = shore_walk("race", ["resume", "gate", "works", "lay pair", "advance 3"])
    if "cell 21.6 J" not in race or "lamp work 20." not in race:
        raise SystemExit(race)
    print("PASS cold race through placed electrical load")
    outing = folder / "Dusk"
    for script, check in [
        ("awakening bank inspect sketch recover gather_101 shape mount wind grip assemble "
         "inscribe_Dusk_4_30 note_Below_the_mill pin teach equip light aim cast steer bind stow "
         "gift_staff advance_15 save quit", "binding 21 60 J"),
        ("resume book", "Shared Dusk v2"),
        ("resume sera_return_staff unbind disassemble provenance", "core #41 540 J at #9"),
    ]:
        proc = subprocess.run([exe, outing], text=True, check=True, capture_output=True,
                              input=script.replace(" ", "\n").replace("_", " ")+"\n")
        if check not in proc.stdout or "Refused" in proc.stdout:
            raise SystemExit(proc.stdout)
        print("PASS", check)
    original = outing.read_bytes()
    for broken in [original[:-2], b"AE99\n", original.replace(b"Dusk", b"Dawn")]:
        outing.write_bytes(broken)
        proc = subprocess.run([exe, outing], input="resume\nsave\n", text=True, capture_output=True)
        if proc.returncode != 1 or outing.read_bytes() != broken or "Original preserved" not in proc.stderr:
            raise SystemExit("Damaged save handling failed")
    print("PASS torn, unknown and altered journals preserved on disk")
