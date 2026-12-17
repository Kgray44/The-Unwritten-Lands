"""Read-only check of one isolated UE review. No access to player save folders."""
import argparse
import re
import struct
from pathlib import Path


def audit(log, profile, route, mode="WayfinderMode"):
    if not profile.name.startswith("WayfinderTest-"):
        raise ValueError("Use an isolated test profile.")
    source = log.read_text(encoding="utf-8", errors="replace")
    if "GENESIS_REVIEW YIELD" in source:
        raise ValueError("Deferred for player activity. Retry in a new test profile.")
    if re.search(r"WAYFINDER FAIL|Fatal error|Assertion failed|Ensure condition failed", source):
        raise ValueError("A route failure or engine diagnostic requires inspection.")
    if f"Game class is '{mode}'" not in source:
        raise ValueError("Wrong game mode.")
    if "LogExit: Exiting." not in source:
        raise ValueError("No engine exit marker.")
    if route == "cost":
        conditions = re.findall(r"WAYFINDER condition=(\d)", source)
        rows = re.findall(r"WAYFINDER profile=(\d+) menu=0 paused=0 n=180 (.*)", source)
        if conditions != list("012120201") or [int(i) for i, _ in rows] != list(range(9)):
            raise ValueError("Expected nine rotated unpaused samples.")
        for mode, (_, row) in zip(conditions, rows):
            print(["disabled", "hidden", "visible"][int(mode)], row)
        return
    if route == "meter" and len(list(profile.rglob("ScreenShot*.png"))) != 1:
        raise ValueError("Expected one photograph during capture.")
    if route == "profile":
        rows = re.findall(r"WAYFINDER profile=(\d+) menu=(\d) paused=(\d) n=180 (.*)", source)
        if [(int(i),int(opened),int(paused)) for i,opened,paused,_ in rows] != [
                (i,1-i%2,0) for i in range(6)]:
            raise ValueError("Six alternating unpaused samples required.")
        for i, opened, _, data in rows:
            print("sample", i, "menu" if int(opened) else "field", data)
        return
    expected = {
        "meter": ("performance controls", ["Tools", "Meter", "Live", "Graph", "Quiet", "Report", "Stopped", "Cleared"]),
        "creek": ("creek instruments", ["Reflections", "Creek", "CleanCreek"]),
        "actions": ("actions", ["Front", "Confirm", "Settings", "Contrast", "Expedition", "Journal", "Session", "Clean"]),
        "pages": ("page sweep", [f"Page{i:02d}" for i in range(19)]),
        "extras": ("camera and index", [f"Bindings{i}" for i in range(5)] + ["Motion", "Geography", "Ink", "Camera", "Explorer", "Eyes"]),
        "bindings": ("bindings", ["Keybinds", "Rebound", "KeySwap", "FieldGuide", "Exposure", "ExposureApplied"]),
        "deep": ("tuning and timeout", ["Frame", "Tuning", "Waves", "Wind", "Light", "Air", "Palette", "Wading", "Revert"]),
        "options": ("options", ["Mix", "Look", "Detail"]),
        "optics": ("optics and journal", ["Optics", "Entry", "SavedNote", "Record", "Album", "Print", "MouseConfirmation", "AfterLens"]),
        "faces": ("five faces", [f"{prefix}Face{i}" for prefix in ("", "Clean") for i in range(1,6)]),
    }
    marker, labels = expected[route]
    if "WAYFINDER PASS " + marker not in source:
        raise ValueError("No explicit success marker.")
    if route == "actions" and "keyboard=1 cursor=1" not in source:
        raise ValueError("No local keyboard focus.")
    if route == "optics" and len(list(profile.rglob("ScreenShot*.png"))) != 2:
        raise ValueError("Expected two independent clean captures.")
    sizes = set()
    seen = set()
    for label in labels:
        paths = list(profile.rglob(label + ".png"))
        if len(paths) != 1:
            raise ValueError(f"Expected exactly one {label} capture.")
        with paths[0].open("rb") as png:
            header = png.read(24)
        if not header.startswith(b"\x89PNG\r\n\x1a\n") or header[12:16] != b"IHDR":
            raise ValueError(f"Invalid PNG header in {label}.")
        sizes.add(struct.unpack(">II", header[16:24]))
        seen.add(paths[0].stat().st_size)
    if (len(sizes) != 1 and route != "deep") or len(seen) < 2:
        raise ValueError("Check viewport changes or repeated captures.")
    print("PASS", route, len(labels), "PNG headers", sorted(sizes), "Visual inspection required.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("route", choices=["actions", "pages", "faces", "profile", "optics", "options", "deep", "bindings", "extras", "creek", "meter", "cost"])
    parser.add_argument("log", type=Path)
    parser.add_argument("profile", type=Path)
    parser.add_argument("--mode",choices=["WayfinderMode","HorizonMode"],default="WayfinderMode")
    args = parser.parse_args()
    audit(args.log, args.profile, args.route, args.mode)
