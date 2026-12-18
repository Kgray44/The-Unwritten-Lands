"""Read-only checks of two private WayfinderWalk editor launches. Requires Pillow."""
import argparse
from pathlib import Path
import re
from PIL import Image
from WayfinderAudit import isolated, png_size, session


def check_controls(source, restart):
    # The tick log samples the screen before dispatch. Solo pause belongs
    # to the reopened book, never to the opening scene or live actions.
    pages = ({0: 0, 41: 25, 42: 26, 43: 26, 45: 28, 48: 28} if restart else
             {0: 0, 1: 15, 2: 2, 3: 2, 5: 0, 6: 0, 7: 28, 8: 28, 9: 30, 10: 30,
              12: 28, 15: 28, 18: 28, 19: 28, 33: 0, 34: 26, 35: 26, 36: 26, 37: 26, 38: 25, 39: 25})
    entries = re.findall(r"WAYFINDER step=(\d+) page=(-?\d+) focus=(-?\d+) keyboard=([01]) cursor=([01]) pause=([01])$", source, re.M)
    if not restart and ("WAYFINDER SEAT denied=" in source or
                        re.findall(r"WAYFINDER SEAT accepted after=(\d+)", source) != ["0"]):
        raise ValueError("Expected a supported seat at the original landing")
    steps = [0, *range(41, 54)] if restart else list(range(40))
    if [int(row[0]) for row in entries] != steps or source.count("WAYFINDER step=") != len(entries):
        raise ValueError("Incomplete or duplicated walk")
    for step, page, focus, keyboard, cursor, paused in entries:
        n = int(step)
        menu = n in pages
        pause = not restart and (n in (5, 6) or n >= 33)
        if (int(page) != pages.get(n, -1) or keyboard != str(int(menu)) or cursor != keyboard
                or not (int(focus) >= 0 if menu else focus == "-1") or paused != str(int(pause))):
            raise ValueError(f"Unexpected input ownership at {step}")


def read_walk(log, profile, restart):
    source = log.read_text(encoding="utf-8", errors="replace")
    flags = session(source, profile, "HorizonMode", "UnrealEditor.exe")
    required = {"-game", "-unattended", "-renderoffscreen", "-wayfinderreview", "-wayfinderwalk",
                "-freegaze", "-fieldcamera"}
    if not required <= flags or ("-walkrestart" in flags) != restart:
        raise ValueError("Wrong editor route")
    check_controls(source, restart)
    stamps = re.findall(r"Session CrashGUID >\s+(UECC-Windows-[0-9A-F]{32})", source)
    if len(stamps) != 1 or source.count("WAYFINDER LENS verified=1") != 1:
        raise ValueError("Missing session ID or private lens readback")
    expected = [("0", "0.950"), ("42", "0.950")] if restart else [("0", "1.000"), ("2", "0.950")]
    if re.findall(r"WAYFINDER MIX step=(\d+) effective=([\d.]+)", source) != expected:
        raise ValueError("Unexpected effective audio mix")
    success = re.findall(r"WAYFINDER PASS walk (.+)", source)
    if restart:
        movement = re.fullmatch(r"restart moved_cm=([\d.]+)", success[0]) if len(success) == 1 else None
        if not movement or float(movement[1]) < 10.:
            raise ValueError("Expected forward travel after closing Field actions")
    elif success != ["capture"]:
        raise ValueError("Missing capture pass")
    shots = ("Restored Point FirstPerson" if restart else
             "SoundApplied Pause FieldActions CameraControls Wave Seated Stand Finder Review Detail Photograph Exported Favorites")
    for label in shots.split():
        path = isolated(profile, "Saved/Screenshots", label + ".png")
        width, height = png_size(path)
        if source.count(f'Tracing Screenshot "{label}" taken with size: {width} x {height}') != 1:
            raise ValueError(f"Missing capture trace for {label}")
    return stamps[0], "-walkinherited" in flags


def pixels(original, exported):
    if png_size(original) != png_size(exported):
        raise ValueError("Export size mismatch")
    with Image.open(original) as first, Image.open(exported) as second:
        if first.convert("RGBA").tobytes() != second.convert("RGBA").tobytes():
            raise ValueError("Export does not preserve pixels")
        if set(second.info) - {"gamma", "srgb", "chromaticity", "dpi", "icc_profile"}:
            raise ValueError("Unexpected metadata on exported image")
    return original.name


def check(first, second, profile):
    a, migrated = read_walk(first, profile, False)
    b, inherited = read_walk(second, profile, True)
    if a == b or migrated != inherited:
        raise ValueError("Expected independent launches with the same setup")
    folder = isolated(profile, "Saved/Screenshots/WindowsEditor")
    originals = [isolated(profile, p) for p in folder.glob("ScreenShot*.png")]
    exports = [isolated(profile, p) for p in (folder / "Exports").glob("*.png")]
    if len(originals) != 1 or len(exports) != 1:
        raise ValueError("Expected one original and one clean copy")
    leaf = pixels(originals[0], exports[0])
    archive = isolated(profile, "Saved/Wayfinder/Player0/Photographs-v1")
    index = isolated(profile, archive, "albums.txt").read_text(encoding="ascii")
    tag = re.fullmatch(r"Albums 1\n" + re.escape(leaf) + r"\|([0-9a-fA-F]{64})\|[1-9]\d*\|1\|1\n", index)
    if not tag or not 128 <= isolated(profile, archive, f"{leaf}.{tag[1]}.lens").stat().st_size <= 512:
        raise ValueError("Expected one favorite in Landscapes with a lens record")
    key_dir = isolated(profile, "Saved/Preferences")
    if migrated and isolated(profile, key_dir, "Keys-0-FieldCamera2.ini").read_bytes() != b"W=D\r\nD=E\r\n":
        raise ValueError("Inherited bindings changed")
    keys = isolated(profile, key_dir, "Keys-0-FieldCamera2-Actions.ini").read_text().splitlines()
    if sorted(keys) != (["D=E", "E=Q", "W=D"] if migrated else ["E=Q"]):
        raise ValueError("Unexpected saved key overrides")
    print("PASS two launches, effective mixer, input, private album, identical export pixels and lens restoration")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("first", "second", "profile"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    check(args.first, args.second, args.profile.absolute())
