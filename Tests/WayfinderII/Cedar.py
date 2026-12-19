"""Solo Windward, default UI, fresh PlayerProof- profile, 1280x720, 24 Hz.
Use the printed sequence as csvExecCmds for 710 frames. Pair --film with
the 266 successive HUD captures. Run without --film for a timing trace.
On restart use the same disposable profile and reopen Wardrobe.
"""
import argparse
from pathlib import Path
import re


def commands(film):
    events = [(191, "Input.+key F10"), (193, "Input.-key F10")]
    events.extend((217 + 4*i, "Down") for i in range(7))
    events.extend([(249, "Enter"), (285, "PageUp")])

    def click(frame, x, y):
        for i, action in enumerate(("Move", "Press", "Release")):
            events.append((frame + i*2, f"{action} {x} {y}"))

    click(325, 90, 355)
    events.append((349, "Press 810 352"))
    events.extend((351 + 2*i, f"Move {810 + 9*i} 352") for i in range(8))
    events.extend([(367, "Release 875 352"), (381, "Zoom 875 352")])
    click(395, 440, 123)
    click(415, 250, 203)
    events.extend([(433, "Gamepad_FaceButton_Left"), (451, "PageDown")])
    click(483, 375, 221)
    click(507, 251, 123)
    click(527, 250, 290)
    events.extend([(557, "PageDown"), (581, "Enter"), (595, "Type Cedar"), (613, "Enter")])
    click(641, 402, 687)
    if film:
        events.extend((f, "Shot") for f in range(160, 691, 2))
    return ",".join(f"{f}:" + (k if k.startswith("Input.") else "Genesis.PlayerInput " + k)
                    for f, k in sorted(events))


def verify(data, profile, film):
    excluded = ("-bookroute", "-legacywardrobe", "-identityreview", "diagnostic wardrobeentry",
                "fitting unavailable", "fatal error", "ensure condition failed")
    if any(s in data.lower() for s in excluded) or commands(film) not in data:
        raise ValueError("Unexpected launch, bypass or error")
    if data.count("PLAYER_INPUT Shot focus=") != (266 if film else 0):
        raise ValueError("Capture count does not match this route")
    remaining = data
    for pattern in ("WAYFINDER_SELECTED Wardrobe", "FITTING_VIEW panel=1 .*dirty=0 outfits=0",
                    "Wayfinder opened SFitting", "panel=0 slot=11 .*dirty=1 .*skin=7 .*eyes=6",
                    "PLAYER_INPUT Zoom", "panel=0 slot=1 .*eyes=1", "PLAYER_INPUT Gamepad_FaceButton_Left",
                    "panel=0 slot=1 .*eyes=6", "panel=1 slot=5 .*coat=1", "panel=1 slot=7 ",
                    "panel=2 .*naming=1", "PLAYER_INPUT Type focus=SEditableText",
                    "panel=2 .*outfits=1 naming=0", "PLAYER_INPUT Release focus=SButton",
                    *(["PLAYER_INPUT Shot focus=SViewport"] if film else []), "LogExit: Exiting"):
        hit = re.search(pattern, remaining)
        if not hit:
            raise ValueError("Missing transition " + pattern)
        remaining = remaining[hit.end():]
    fields = profile.strip().split("|")
    if len(fields) != 7 or fields[0] != "Windward/1" or fields[2:6] != ["142771639", "134217728", "142639104", "Cedar"]:
        raise ValueError("Unexpected saved appearance or named outfit")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--film", action="store_true")
    parser.add_argument("--verify", nargs=2, type=Path, metavar=("LOG", "WARDROBE"))
    args = parser.parse_args()
    if not args.verify:
        print(commands(args.film))
    else:
        log, wardrobe = args.verify
        verify(log.read_text(errors="replace"), wardrobe.read_text(encoding="utf-8-sig"), args.film)
        print("PASS Cedar input sequence, native transitions and saved selections")
