"""Audit a finished offscreen WII interaction route. Never starts Unreal."""
import argparse
import json
import re
from pathlib import Path

from PIL import Image


def require(ok, why):
    if not ok:
        raise ValueError(why)


def check_pause_return(log):
    # UE log frame prefixes wrap and can lag during asynchronous logging.
    # Use the game-thread marker after the exact frame guard instead.
    marker = "WII pause return next frame"
    handoff = "WII menu handoff focus=1 capture=1 active=1 lock=1 cameraBusy=0"
    require(log.count(marker) == 1 and log.count("WII menu handoff ") == 1,
            "expected one next-frame pause handoff")
    begin = log.find("WII stage=21 ")
    require(0 <= begin < log.find(marker) < log.find(handoff) < log.find("WII stage=22 open=1 active=1 free=0 "),
            "pause shortcut did not regain gameplay focus before opening the wheel")


def audit(receipt, size):
    run = json.loads(receipt.read_text(encoding="utf8"))
    name = run["job"]
    require(run["owner"] == "wayfinder" and re.fullmatch(r"WayfinderTest-WII-[\w-]+", name), "unexpected job")
    require(run["outcome"] == "released" and not run["contended"] and
            run["code"] == run["childCode"] == 0, "incomplete or contended")
    log = (receipt.parent / (name + ".log")).read_text(errors="replace")
    require("LogExit: Exiting" in log, "missing exit")
    require("Game class is 'HorizonMode'" in log and "GENESIS_ISLAND digest=84a44bd3" in log, "wrong route")
    errors = re.findall(r"(?:WII FAIL|: Error:|Fatal error|Ensure condition failed).*", log)
    require(not errors, " / ".join(errors[:5]))
    states = [tuple(map(int, entry)) for entry in re.findall(
        r"WII stage=(-?\d+) open=(\d) active=(\d) free=(\d) gesture=(\d+) capture=(\d+)", log)]
    pages = "-WheelPages" in log
    control = "-WheelInput" in log
    if control:
        check_pause_return(log)
        require(log.count("WII input ready after portrait") == 1 and
                log.find("WII stage=60 ") < log.find("WII input ready after portrait") < log.find("WII stage=61 "),
                "missing return to idle before press-mode test")
        require(pages and "WII INPUT END cancel apply reload changed-aim focus-loss pad-confirm" in log,
                "incomplete input-mode route")
    if pages:
        require("WII PAGES END" in log, "incomplete journal route")
        require(f"WII PRINT queued and decoded cancellation, alternate image {size[0]}x{size[1]}, focus restored" in log,
                "missing original-size photo or cancellation check")
    require([v[0] for v in states] == list(range(-7, 69 if control else 49 if pages else 26)) and "WII END neutral" in log, "missing route stages")
    frames = {v[0]: v[1:] for v in states}
    for step in (2, 3, 5, 6, 7, 10, 11, 12, 15, 16, 17, 19, 22, 23, 24):
        require(frames[step][:3] == (1, 1, 0), f"wheel focus at {step}")
    for step in (-1, 0, 4, 8, 13, 18, 20, 25):
        require(frames[step][:3] == (0, 0, 1) and frames[step][-1] == frames[0][-1], f"handback at {step}")
    for step, gesture in ((4, 0), (8, 1), (18, 0), (20, 0), (25, 8)):
        require(frames[step][3] == gesture, f"gesture at {step}")
    require(frames[13][3] in (0, 11), "unexpected seat outcome")
    seat = "Seated" if frames[13][3] == 11 else "Refused"
    root = receipt.parent.parent / "Tests" / name / "Saved" / "Screenshots"
    labels = ["Landing", "Pause", "World", "Neutral", "WaveAim", "Wave", "SeatAim", seat, "Step", "Contrast"]
    if pages:
        labels.extend(["LargeJournal", "Finder", "Journal", "Album", "Print", "Settings"])
        require(frames[48][:3] == (0, 0, 1), "handback after settings")
    if control:
        labels.append("PressMode")
        for step in (62, 63, 64, 66, 67):
            require(frames[step][:4] == (1, 1, 0, 0), f"press mode at {step}")
        for step in (61, 65, 68):
            require(frames[step][:3] == (0, 0, 1) and frames[step][-1] == frames[0][-1],
                    f"input mode handback at {step}")
        require(frames[65][3] == 0 and frames[68][3] == 1, "focus cancellation or pad confirmation failed")
        record = root.parent / "Wayfinder" / "Player0" / "GestureInput.txt"
        require(record.read_bytes() == b"Press", "wrong saved setting")
    for label in labels:
        with Image.open(root / (label + ".png")) as image:
            require(image.size == tuple(size) and image.format == "PNG", label + " size or format")
            image.verify()
    checks = re.findall(r"WII focus=(\d) captured=(\d) wheelCaptured=(\d) lock=(\d) hide=(\d)", log)
    if control:
        require(checks, "input-mode route needs actual capture checks")
    if checks:
        require(len(checks) == len(states), "missing capture observations")
        for step in (4, 8, 13, 18, 20, 25) + ((61, 65, 68) if control else ()):
            require(checks[step+7] == checks[7] and checks[7][:2] == ("1", "1"), f"viewport capture at {step}")
    if "-WheelReel" in log:
        reel = re.findall(r"WII frame=(\d+) time=([\d.]+)(?: stage=(\d+))?", log)
        require(2 <= len(reel) <= 90, "missing or oversized recording")
        ticks = [float(t) for _, t, _ in reel]
        require(all(a < b for a, b in zip(ticks, ticks[1:])), "recording timestamps")
        for index, (number, _, _) in enumerate(reel):
            require(index == int(number), "out-of-order recording")
            with Image.open(root / f"Film{index:03d}.png") as frame:
                require(frame.size == tuple(size) and frame.format == "PNG", "recorded frame format")
                frame.verify()
        stages = {int(stage) for _, _, stage in reel if stage}
        if stages:
            require({8, 13, 18} <= stages, "missing wave, seated or stand transition")
        print("Reel", len(reel), "frames over", round(ticks[-1] - ticks[0], 3), "seconds")
    print("Route PASS", "checkout HEAD at launch", run["revision"], size, "seat result", seat,
          "actual Slate capture", "PASS" if checks else "NOT RUN")
    print("Human input, immersion, owner approval and performance NOT RUN by this audit.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("receipt", type=Path)
    parser.add_argument("size", type=int, nargs=2)
    args = parser.parse_args()
    audit(args.receipt, args.size)
