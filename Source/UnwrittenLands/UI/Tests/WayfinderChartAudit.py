"""Validate a fresh private editor journal, its restart, or two-photo selection."""
import argparse
import re
from pathlib import Path
from WayfinderAudit import isolated, png_size, session


def ordered(data, markers):
    start = -1
    for token in markers:
        at = data.find(token)
        if at <= start or data.count(token) != 1:
            raise ValueError("Missing, duplicate or out-of-order event: " + token)
        start = at


def check(data, route):
    book = route != "preview"
    restart = route == "restart"
    if book:
        steps = [0, 20, 1]
        if restart:
            steps += [6, 7, 35, 36]
            names = "ReopenedPlaceNote ReopenedPrint"
            end = "atlas restart, route and place note, linked print and release"
        else:
            steps += [40, 37, 38, 39, *range(2, 8), *range(21, 35), *range(8, 18), 41, 42, 18, 19]
            names = ("FirstMap NewPlaceNote SavedPlaceNote MappedPrint PhotoPin PlacePrint "
                     "Route Unsurveyed Instruments PersonalPin Shoreline")
            end = "atlas, place note, walk, pan, instruments and release"
        events = ["WAYFINDER ATLAS staleRegion=0 unsupportedVisible=0 restored=1"]
        if not restart:
            events += ["WAYFINDER ATLAS linked=1 wrongPlace=0 wrongWorld=0 wrongHash=0 wrongLeaf=0 unknown=0",
                       "WAYFINDER ATLAS cancelled=1 queuedCancel=1 queuedRetry=1",
                       "WAYFINDER ATLAS browseFirst=1 singleCentre=1 newEntries=0 tripUnchanged=1",
                       "WAYFINDER ATLAS readingSheet=1 centreClear=1 hintMoved=1",
                       "WAYFINDER ATLAS centredPin=1 surveyed=1 newEntries=0 selectionChanged=0"]
    else:
        steps = [0, 1, 22, 26, *range(2, 10), 23, 24, 25, 42, *range(27, 32), 41, 32, 33, 43, 44, 45, *range(34, 40), 46, 47, 40]
        names = "WideFinder TightFinder Newest BackToJournal Reopened FieldOriginal Earlier Original Restored RemainingFavorite"
        end = "facing page, rapid return, original and release"
        events = ["WAYFINDER PROOF unsupportedVisible=0", "WAYFINDER PROOF rapidBack=1",
                  "WAYFINDER PROOF removedLastRow=1 emptyFilter=1"]
        loaded = re.findall(r"WAYFINDER PROOF begin=(\d+) total=(\d+)$", data, re.M)
        seen = re.findall(r"WAYFINDER PROOF shown=(\d+) width=(\d+) height=(\d+) lens=(\d)$", data, re.M)
        if loaded != [("0", "2")] * 3 + [("1", "2")] * 2 + [("0","1")] or [
                (n, lens) for n, _, _, lens in seen] != [("0","1")] * 3 + [("1","0")] * 2 + [("0","1")]:
            raise ValueError("Unexpected eager load, stale frame or wrong return selection")
        if any(min(int(w), int(h)) < 1 or max(int(w), int(h)) > 512 for _, w, h, _ in seen):
            raise ValueError("Out-of-bounds preview")
    ordered(data, events + ["WAYFINDER PASS " + end, "LogExit: Exiting."])
    rows = [tuple(map(int, row)) for row in re.findall(
        r"WAYFINDER step=(\d+) page=(-?\d+) focus=(-?\d+) keyboard=(\d) cursor=(\d) pause=(\d)$", data, re.M)]
    sequence = [r[0] for r in rows]
    if book and not restart and 1 < sequence.count(25) <= 41:
        at = sequence.index(25)
        sequence[at:at+sequence.count(25)] = [25]
    if sequence != steps or len(rows) != data.count("WAYFINDER step="):
        raise ValueError("Unexpected route: " + str(sequence))
    for n, page, focus, keyboard, cursor, pause in rows:
        if book:
            playing = n in (37, 38, 8, 9, 10) or 21 <= n <= 27
            unpaused = restart or n in (0, 20, 1, 40)
        else:
            playing = 1 <= n <= 9 or 22 <= n <= 27 or n == 42
            unpaused = n == 0
        if (page < 0) != playing or (focus < 0) != playing or cursor != int(not playing):
            raise ValueError(f"Wrong input ownership at step {n}")
        if pause != int(not (playing or unpaused)):
            raise ValueError(f"Wrong pause state at step {n}")
        if not playing and not keyboard and page != 8:
            raise ValueError(f"Missing keyboard focus at step {n}")
    return names.split()


def audit(log, profile, route):
    data = log.read_text(encoding="utf-8", errors="replace")
    flags = session(data, profile, "HorizonMode", "UnrealEditor.exe")
    need = {"-game", "-unattended", "-renderoffscreen", "-wayfinderreview", "-freegaze", "-fieldcamera"}
    need |= {"-wayfinderproofs"} if route == "preview" else {"-wayfinderatlas", "-explorerjourney"}
    if not need <= flags or ("-atlasrestart" in flags) != (route == "restart"):
        raise ValueError("Unexpected launch profile")
    names = check(data, route)
    for name in names:
        path = isolated(profile, "Saved/Screenshots", name + ".png")
        if png_size(path) != (1536, 864) or data.count(f'Tracing Screenshot "{name}" taken with size: 1536 x 864') != 1:
            raise ValueError("Unexpected capture " + name)
    photos = isolated(profile, "Saved/Screenshots/WindowsEditor")
    originals = [isolated(profile, p) for p in photos.glob("ScreenShot*.png")]
    if len(originals) != (2 if route == "preview" else 1):
        raise ValueError("Unexpected number of shutter photos")
    lens_count = 0
    for file in originals:
        png_size(file)
        records = [isolated(profile, p) for p in profile.rglob(file.name + ".*.lens")]
        lens_count += len(records)
        if len(records) > 1 or (records and not 0 < records[0].stat().st_size <= 512):
            raise ValueError("Unexpected local lens record")
    if lens_count != 1:
        raise ValueError("Expected exactly one field camera lens record")
    if route != "preview":
        trails = [isolated(profile, p) for p in profile.rglob("*.trail")]
        if len(trails) != 1 or not trails[0].stat().st_size:
            raise ValueError("Missing or ambiguous survey")
    print(f"PASS {route}, {len(names)} interface frames and {len(originals)} private originals. Review visuals separately.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("route", choices=["preview", "atlas", "restart"])
    parser.add_argument("log", type=Path)
    parser.add_argument("profile", type=Path)
    args = parser.parse_args()
    audit(args.log, args.profile, args.route)
