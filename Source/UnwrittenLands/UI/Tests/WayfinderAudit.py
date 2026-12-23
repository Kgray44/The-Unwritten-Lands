"""Read-only check of one isolated UE review. No access to player save folders."""
import argparse
import hashlib
import re
import struct
import zlib
from pathlib import Path


# ReviewStep records each sample *before* the action. These routes must leave
# the opening book, take and release their own solo pause, or stay at arrival.
# Each sample is either a live menu (0), a paused menu (1), or play (.).
STATES = {
    "actions": "00000000..11111111111..",
    "bindings": "0000000....111..1.",
    "optics": "000000000000000000000..",
    "options": "00000000",
}


def session(source, profile, mode, executable):
    if not profile.name.startswith("WayfinderTest-") or profile.resolve() != profile.absolute():
        raise ValueError("Use an isolated test profile.")
    if "GENESIS_REVIEW YIELD" in source:
        raise ValueError("Deferred for player activity. Retry in a new test profile.")
    if re.search(r"WAYFINDER FAIL|Fatal error|Assertion failed|Ensure condition failed|Unhandled Exception", source, re.I):
        raise ValueError("A route failure or engine diagnostic requires inspection.")
    if re.findall(r"LogLoad: Game class is '([^']+)'", source) != [mode]:
        raise ValueError("Wrong game mode.")
    if re.findall(r"LogInit: ExecutableName: (\S+)", source) != [executable]:
        raise ValueError("Wrong runtime or mixed logs.")
    if source.count("LogExit: Exiting.") != 1 or source.index("LogExit: Exiting.") < source.index("LogLoad: Game class"):
        raise ValueError("No engine exit marker.")
    commands = re.findall(r"LogInit: Command Line: (.*)", source)
    if len(commands) != 1:
        raise ValueError("Expected a single launch command.")
    args = [arg.replace('"', '') for arg in re.findall(r'(?:[^\s"]+|"[^"]*")+', commands[0])]
    roots = [Path(arg.split("=", 1)[1]) for arg in args if arg.lower().startswith("-userdir=")]
    flags = {arg.lower() for arg in args}
    if roots != [profile.absolute()] or not {"-savetouserdir", "-waymarktest"} <= flags:
        raise ValueError("Log does not identify this isolated test profile.")
    for metadata in re.findall(r"Metadata set : commandline=(.*)", source):
        user_dirs = re.findall(r'(?:^|\s)-UserDir=(?:"([^"]+)"|([^\s"]+))', metadata, re.I)
        if user_dirs and [Path(a or b) for a, b in user_dirs] != roots:
            raise ValueError("Profiler and initialization command lines disagree about the test profile.")
    return flags


def check_input(source, route, marker, require_focus=False, *, free_gaze=False):
    rows = re.findall(r"WAYFINDER step=(\d+) page=(-?\d+) focus=(-?\d+) keyboard=([01]) cursor=([01]) pause=([01])$", source, re.M)
    if not rows or len(rows) != source.count("WAYFINDER step="):
        raise ValueError("Missing or malformed input samples.")
    # Historical reviews predate the second-print and rebind cancellation checks.
    token = {"optics": "WAYFINDER keyboard return verified", "bindings": "WAYFINDER keyboard bindings verified"}.get(route)
    verified = bool(token and source.count(token) == 1)
    if require_focus and not verified:
        raise ValueError("Missing keyboard return evidence for this route.")
    extended = route == "optics" and verified
    states = ""
    index = 0
    for step, page, focus, keyboard, cursor, pause in rows:
        # Extras repeats step 15 for up to 32 additional inspector pages.
        repeated = route == "extras" and index == 16 and step == "15" and page == "19"
        playing = page == "-1"
        # The print's text editor takes keyboard focus while the cursor stays visible.
        editing = extended and step == "22" and page == "8"
        expected_key = "0" if playing or editing else "1"
        expected_cursor = "0" if playing else "1"
        # Frame is the full-screen viewfinder and deliberately has no rows.
        has_row = not playing and page != "23"
        if ((int(step) != index and not repeated) or keyboard != expected_key or cursor != expected_cursor
                or (int(focus) >= 0) != has_row
                or (playing and (focus != "-1" or pause != "0"))):
            raise ValueError(f"Unexpected input ownership or sequence at step {index}.")
        if not repeated:
            index += 1
        states += "." if playing else pause
    if route == "extras" and (index != 25 or len(rows) > index + 32):
        raise ValueError("Incomplete or excessive inspector sweep.")
    expected_states = "0" * 25 + "...." if extended else STATES.get(route)
    if expected_states and states != expected_states:
        raise ValueError("Unexpected menu, field or pause transitions.")
    if verified and not source.rindex("WAYFINDER step=") < source.index(token) < source.index("WAYFINDER PASS "):
        raise ValueError("Keyboard return evidence is out of sequence.")
    # Step 21 samples the first photo before Down selects the second.
    if extended and [r[1:3] for r in rows[21:25]] != [("25", "0"), ("8", "0"), ("25", "1"), ("25", "1")]:
        raise ValueError("Expected the second photograph before and after canceling the draft.")
    if route == "bindings" and verified and rows[3][1:3] != ("15", "5" if free_gaze else "4"):
        raise ValueError("Expected the field guide binding to retain focus.")
    # EFieldPage::Confirm must still be visible immediately before Swap keys.
    if route == "bindings" and [r[1] for r in rows[4:7]] != ["15", "4", "4"]:
        raise ValueError("Missing controls to conflict confirmation transition.")
    if re.findall(r"WAYFINDER PASS (.*)", source) != [marker] or not (
            source.index("LogLoad: Game class") < source.index("WAYFINDER step=")
            <= source.rindex("WAYFINDER step=") < source.index("WAYFINDER PASS ") < source.index("LogExit: Exiting.")):
        raise ValueError("Expected one matching success marker after the final step and before exit.")
    return verified


def check_book(source, route, flags):
    """Check both contiguous traces in one real process. The step number restarts only at the named boundary."""
    if route == "tour":
        switches = {"-wayfinderpages", "-wayfindershortcuts"}
        expected = ["page sweep", "shortcuts, protected drafts, capture and release"]
        pages = [0, 2, 2, 4, 4, 11, 11, 20, 20, 10, 10, 4, 4, 8, 8, 1, 1, -1]
        device = [("0", "1", "1.000"), ("0", "5", "0.950")]
        if source.count("WAYFINDER water controls changed=5 restored=5") != 1:
            raise ValueError("Missing live water tuning or exact restore.")
    else:
        switches = {"-wayfindersaved", "-wayfinderlibrary"}
        expected = ["restart settings and field note", "private library, cancel, page, filter and close"]
        pages = [0, 1, 25]
        device = [("1", "1", "0.950")]
    if not switches <= flags or re.findall(r"WAYFINDER PASS (.*)", source) != expected:
        raise ValueError("Missing paired review switches or ordered completion markers.")
    left, right = source.split("WAYFINDER PASS " + expected[0], 1)
    if not source.index("LogLoad: Game class") < source.index("WAYFINDER step=") or not (
            source.rindex("WAYFINDER step=") < source.index("WAYFINDER PASS " + expected[1]) < source.index("LogExit: Exiting.")):
        raise ValueError("Unexpected review boundaries.")
    pattern = r"WAYFINDER step=(\d+) page=(-?\d+) focus=(-?\d+) keyboard=([01]) cursor=([01]) pause=([01])$"
    for part, count, target in [(left, 43 if route == "tour" else 5, None if route == "tour" else [0, 2, 2, 1, 1]),
                                (right, len(pages), pages)]:
        rows = re.findall(pattern, part, re.M)
        if len(rows) != count or part.count("WAYFINDER step=") != count:
            raise ValueError("Missing or repeated review steps.")
        for index, (step, page, focus, keyboard, cursor, pause) in enumerate(rows):
            playing = page == "-1"
            editor = part is right and route == "tour" and index in (13, 14)
            if (int(step) != index or (target and int(page) != target[index])
                    or int(focus) < 0 and not playing or playing and focus != "-1"
                    or int(keyboard) != int(not (editor or playing)) or int(cursor) != int(not playing) or pause != "0"):
                raise ValueError(f"Unexpected page, focus or input ownership at step {index}.")
    if re.findall(r"WAYFINDER OUTPUT restart=(\d+) step=(\d+) mix=([\d.]+)", source) != device:
        raise ValueError("Unexpected audio device readback.")
    if route == "restore" and re.findall(r"WAYFINDER collection ready (.*)", source) != ["count=9220 limited=0"]:
        raise ValueError("Missing, truncated or stale private library result.")


def isolated(profile, *parts):
    path = profile.absolute().joinpath(*parts)
    if not path.resolve(strict=True).is_relative_to(profile.absolute()):
        raise ValueError("Evidence leaves the isolated test profile.")
    return path


def png_size(path):
    with path.open("rb") as png:
        if png.read(8) != b"\x89PNG\r\n\x1a\n":
            raise ValueError(f"Invalid PNG header in {path.name}.")
        size = None
        pixels = False
        while len(header := png.read(8)) == 8:
            length, kind = struct.unpack(">I4s", header)
            if size is None and (kind != b"IHDR" or length != 13):
                break
            crc = zlib.crc32(kind)
            remaining = length
            while remaining:
                chunk = png.read(min(remaining, 1024 * 1024))
                if not chunk:
                    raise ValueError(f"Truncated PNG in {path.name}.")
                if size is None:
                    size = struct.unpack(">II", chunk[:8]) if len(chunk) == 13 else (0, 0)
                crc = zlib.crc32(chunk, crc)
                remaining -= len(chunk)
            if png.read(4) != struct.pack(">I", crc):
                break
            if kind == b"IDAT" and length:
                pixels = True
            if kind == b"IEND":
                if not length and pixels and all(size) and not png.read(1):
                    return size
                break
        raise ValueError(f"Incomplete or corrupt PNG in {path.name}.")


def digest(path):
    with path.open("rb") as file:
        return hashlib.file_digest(file, "sha256").hexdigest()


def photo_note(profile, platform, source):
    folder = isolated(profile, "Saved/Screenshots", platform)
    photos = [isolated(profile, p) for p in sorted(folder.glob("ScreenShot*.png"))]
    if len(photos) != 2 or png_size(photos[0]) != png_size(photos[1]) or digest(photos[0]) == digest(photos[1]):
        raise ValueError("Expected two different photographs at one resolution.")
    notes = list(isolated(profile, "Saved/Wayfinder/Player0/Notes-v1").glob("Note_*.txt"))
    if len(notes) != 1:
        raise ValueError("Expected one saved photo note.")
    note = isolated(profile, notes[0])
    record = note.read_text(encoding="utf-8")
    lens = re.match(re.escape(photos[0].name) + r"\s+·\s+(\d+)°\s+·\s+bearing (\d+)°", record)
    cameras = re.findall(r"GENESIS_PHOTO position=.*? rotation=P=\S+ Y=(-?[\d.]+) R=\S+ fov=([\d.]+)", source)
    if not lens or len(cameras) != 2:
        raise ValueError("Photo note does not reference the first capture and lens metadata.")
    yaw, fov = map(float, cameras[0])
    # The note rounds to whole degrees and wraps signed camera yaw at north.
    if abs(int(lens[1]) - fov) > .51 or abs((int(lens[2]) - yaw + 180) % 360 - 180) > .51:
        raise ValueError("Photo note does not match the first camera angle.")
    return photos, note


def check_saved(source, profile, route, mode, flags=frozenset()):
    if route == "optics":
        photos, _ = photo_note(profile, "WindowsEditor", source)
        traces = re.findall(r'Tracing Screenshot "(ScreenShot\d+)" taken with size: (\d+) x (\d+)', source)
        if [(name, (int(w), int(h))) for name, w, h in traces] != [(p.stem, png_size(p)) for p in photos]:
            raise ValueError("Photographs do not match the logged captures.")
        if source.count("GENESIS_PHOTO position=") != 2 or not (
                source.index(f'"{photos[0].stem}"') < source.index('Tracing Screenshot "SavedNote"')
                < source.index('Tracing Screenshot "Print"') < source.index(f'"{photos[1].stem}"')):
            raise ValueError("Missing photo, note or album transition.")
    if route not in {"actions", "bindings", "options", "tour", "restore"}:
        return
    player = isolated(profile, "Saved/Wayfinder/Player0")
    legacy = player / "Interface.txt"
    gaze = "-freegaze" in flags
    version = (8 if (player / "Interface.v8.txt").exists() else 7) if gaze else 5
    current = player / f"Interface.v{version}.txt"
    # Older independent WayfinderMode trials predate the separate v5 file.
    path = legacy if mode == "WayfinderMode" and not current.exists() else current
    fields = isolated(profile, path).read_text(encoding="utf-8").split()
    if len(fields) != {5: 20, 7: 33, 8: 37}[version] or fields[0] != f"Wayfinder/{version}":
        raise ValueError(f"Expected a v{version} test profile.")
    if route == "actions" and fields[1:5] != ["2", "115", "1", "1"]:
        raise ValueError("Expedition and accessibility changes were not saved.")
    if route in {"tour", "restore"}:
        if version != 8 or fields[2:4] != ["100", "1"] or fields[6] != "95":
            raise ValueError("Expected default scale, high contrast and 95 percent volume.")
        notes = list(isolated(profile, player / "Notes-v1").glob("Note_*.txt"))
        if len(notes) != 1 or not re.fullmatch(
                r"Windward   ·   \d{3}°   ·   Wind \d+\.\d m/s   ·   Rain \d+%   ·   First walk",
                isolated(profile, notes[0]).read_text(encoding="utf-8")):
            raise ValueError("Expected one private field observation.")
    suffix = "-FieldCamera2" if gaze and "-fieldcamera" in flags else "-FreeGaze" if gaze else ""
    keys = profile / "Saved/Preferences" / f"Keys-0{suffix}-Actions.ini"
    if not keys.exists():
        keys = keys.with_name(f"Keys-0{suffix}.ini")
    if route == "bindings" and (fields[9] != "-5" or isolated(profile, keys).stat().st_size):
        raise ValueError("Expected default camera exposure and a cleared key override file.")
    if route == "options":
        if fields[6:8] != ["100", "0"] or fields[10:19] != "100 100 100 100 105 105 5 1 0".split():
            raise ValueError("Expected reset audio, canceled FOV and applied look controls.")
        if mode == "HorizonMode" and legacy.exists():
            old = isolated(profile, legacy).read_text(encoding="utf-8").split()
            if len(old) != 10 or old[0] != "Wayfinder/3" or old[9] != fields[9]:
                raise ValueError("Expected the seeded v3 exposure to survive migration.")


def audit(log, profile, route, mode="WayfinderMode", require_focus=False):
    if require_focus and route not in {"bindings", "optics"}:
        raise ValueError("Use --require-focus with bindings or optics.")
    source = log.read_text(encoding="utf-8", errors="replace")
    flags = session(source, profile, mode, "UnrealEditor.exe")
    if not {"-game", "-unattended", "-renderoffscreen", "-wayfinderreview"} <= flags:
        raise ValueError("Expected an offscreen editor game review.")
    switches = {"bindings": "-bindingreview", "optics": "-wayfinderoptics", "options": "-wayfinderoptions"}
    if route in switches and switches[route] not in flags:
        raise ValueError("Missing command-line switch for the requested route.")
    if route == "cost":
        conditions = re.findall(r"WAYFINDER condition=(\d)", source)
        rows = re.findall(r"WAYFINDER profile=(\d+) menu=0 paused=0 n=180 (.*)", source)
        if conditions != list("012120201") or [int(i) for i, _ in rows] != list(range(9)):
            raise ValueError("Expected nine rotated unpaused samples.")
        for mode, (_, row) in zip(conditions, rows):
            print(["disabled", "hidden", "visible"][int(mode)], row)
        return
    if route == "meter" and len(list(isolated(profile, "Saved/Screenshots/WindowsEditor").glob("ScreenShot*.png"))) != 1:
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
        "tour": (None, [f"Page{i:02d}" for i in range(19)] +
                 ["Streams", "ReadyToApply", "Quick", "Protect", "Mixer", "Stride", "Large", "LargeProtect", "Observation", "Journal"]),
        "restore": (None, ["SavedQuick", "SavedJournal"]),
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
    if route in {"tour", "restore"}:
        check_book(source, route, flags)
    elif check_input(source, route, marker, require_focus, free_gaze="-freegaze" in flags) and route == "optics":
        labels.append("ReturnPhoto")
        if "-wayfinderphototiming" in flags or "WAYFINDER photo draft beside focused editor" in source:
            labels.append("PhotoDraft")
    check_saved(source, profile, route, mode, flags)
    sizes = set()
    seen = set()
    for label in labels:
        path = isolated(profile, "Saved/Screenshots", label + ".png")
        width, height = png_size(path)
        if source.count(f'Tracing Screenshot "{label}" taken with size: {width} x {height}') != 1:
            raise ValueError(f"Missing or mismatched capture trace for {label}.")
        sizes.add((width, height))
        seen.add(path.stat().st_size)
    if (len(sizes) != 1 and route != "deep") or len(seen) < 2:
        raise ValueError("Check viewport changes or repeated captures.")
    print("PASS", route, len(labels), "PNG structures and traces", sorted(sizes), "Visual inspection required.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("route", choices=["actions", "pages", "faces", "profile", "optics", "options", "deep", "bindings", "extras", "creek", "meter", "cost", "tour", "restore"])
    parser.add_argument("log", type=Path)
    parser.add_argument("profile", type=Path)
    parser.add_argument("--mode",choices=["WayfinderMode","HorizonMode"],default="WayfinderMode")
    parser.add_argument("--require-focus", action="store_true", help="Require the extended bindings or optics keyboard checks.")
    args = parser.parse_args()
    try:
        audit(args.log, args.profile, args.route, args.mode, args.require_focus)
    except (ValueError, OSError) as error:
        parser.exit(1, f"Review unavailable or invalid. {error}\n")
