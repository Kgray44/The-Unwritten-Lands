"""Read-only checks for the two attended launches in I01/037-acceptance.md.

No game launch, input injection or file writes. The digest checks disk continuity.
Reading the controls and using the bindings in the second process is a manual check.
"""
import argparse
from datetime import datetime
import hashlib
from pathlib import Path
import re

from WayfinderAudit import digest, isolated, photo_note, session


# Pinned to the published 037-files manifest, independent of the current launcher.
RECEIPT = "deb4a1b54ab595a9392de9eb276ed11f45c6e0f1ba89c3379bd6c3f61cf91431"
EXECUTABLE = "55537e43ba3fdb65fd2c5e24f2d9b53043869ad856e7d44bf98b4ea80c8140db"
BINARIES = Path("Windows/UnwrittenLands/Binaries/Win64")


def identify(slot):
    if (digest(slot / "receipt.json") != RECEIPT
            or digest(slot / BINARIES / "UnwrittenLands.exe") != EXECUTABLE):
        raise ValueError("Receipt or runtime does not match published 037.")


def launch(log, slot, profile, captures):
    source = log.read_text(encoding="utf-8", errors="replace")
    flags = session(source, profile, "HorizonMode", "UnwrittenLands.exe")
    if flags & {"-unattended", "-wayfinderreview", "-wayfinderskipfront", "-fivefaces", "-renderoffscreen"}:
        raise ValueError("Expected the ordinary attended front door.")
    bases = [Path(p) for p in re.findall(r"LogInit: Base Directory: (.+)", source)]
    if bases != [slot.absolute() / BINARIES] or "LogInit: Build Configuration: Development" not in source:
        raise ValueError("Wrong package location or configuration.")
    ids = re.findall(r"Session CrashGUID >\s+(UECC-Windows-[0-9A-F]{32})\b", source)
    times = re.findall(r"Log file (open|closed), (\d+/\d+/\d+ \d+:\d+:\d+)", source)
    if len(ids) != 1 or [event for event, _ in times] != ["open", "closed"]:
        raise ValueError("Expected a complete run with one engine session ID.")
    start, end = [datetime.strptime(t, "%m/%d/%y %H:%M:%S") for _, t in times]
    if start >= end or source.count("GENESIS_PHOTO position=") != captures:
        raise ValueError("Unexpected process interval or number of photo requests.")
    return ids[0], start, end


def baseline(profile, first):
    # A clean profile, exactly three overrides and two non-default choices.
    keys = isolated(profile, "Saved/Preferences/Keys-0.ini")
    if sorted(keys.read_text(encoding="utf-8").splitlines()) != ["A=W", "H=Q", "W=A"]:
        raise ValueError("Expected Q for the guide and the confirmed W/A swap.")
    prefs = isolated(profile, "Saved/Wayfinder/Player0/Interface.v5.txt")
    fields = prefs.read_text(encoding="utf-8").split()
    if len(fields) != 20 or fields[0] != "Wayfinder/5" or fields[9] != "-4" or fields[14] != "105":
        raise ValueError("Expected v5 with daylight at -0.4 EV and mouse at 105%.")
    photos, note = photo_note(profile, "Windows", first.read_text(encoding="utf-8", errors="replace"))
    stamp = hashlib.sha256(bytes.fromhex(digest(first)))
    for path in [keys, prefs, note, *photos]:
        stamp.update(path.relative_to(profile.absolute()).as_posix().encode())
        stamp.update(bytes.fromhex(digest(path)))
    return stamp.hexdigest()


def compare(slot, profile, first, second, stamp):
    first_id, _, end = launch(first, slot, profile, 2)
    second_id, start, _ = launch(second, slot, profile, 0)
    if first_id == second_id or end >= start:
        raise ValueError("Expected two distinct, ordered, non-overlapping sessions.")
    if baseline(profile, first) != stamp:
        raise ValueError("First log or saved evidence changed across launches.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("slot", type=Path, help="Managed slot 37 with its receipt and Windows folder")
    parser.add_argument("--profile", type=Path, help="Isolated WayfinderTest-... user directory")
    parser.add_argument("--first", type=Path, help="Log of the first complete session")
    parser.add_argument("--second", type=Path, help="Log of the subsequent read-back session")
    parser.add_argument("--stamp", help="Digest printed after the first exit")
    args = parser.parse_args()
    if bool(args.first) != bool(args.profile) or bool(args.second) != bool(args.stamp) or (args.second and not args.first):
        parser.error("Use --profile and --first together. Add --second and --stamp for comparison.")
    try:
        identify(args.slot)
        if args.second:
            compare(args.slot, args.profile, args.first, args.second, args.stamp)
            print("PASS 037 log separation and file continuity. Verify in-game read-back separately.")
        elif args.first:
            launch(args.first, args.slot, args.profile, 2)
            print(baseline(args.profile, args.first))
        else:
            print("PASS 037 receipt and executable only. No UI or restart test performed.")
    except (ValueError, OSError) as error:
        parser.exit(1, f"Evidence check failed. {error}\n")


if __name__ == "__main__":
    main()
