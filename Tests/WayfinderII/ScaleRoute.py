"""Private BookRoute events and post-exit checks. Never launches UE or writes a profile.

Use one new BookRoute-* UserDir for cancel, native, auto, restart in order.
Run each separately under Core's normal Windward guard with -CoveMenuReview,
-BookRoute -WaymarkTest -SaveToUserDir -unattended -RenderOffscreen
-Deterministic -fps=24. No -NoIni, benchmark, alternate bindings or overrides.
For each phase, e.g. python -B Tests/WayfinderII/ScaleRoute.py native
prints the csvExecCmds argument and reports frame/second budgets on stderr.
Use -ExecCmds="CsvProfile FRAMES=N" and a different -abslog for each process.
After exit, BEFORE the next boot, append --check LOG PROFILE. Keep that stdout
as the phase receipt. Pass --prior RECEIPT for all checks after cancel.
The probes are console reads only. Review the requested labels in the shots,
and compare actual RAD_VIEW records separately if captured.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
import re
import sys

PHASES = ("cancel", "native", "auto", "restart")
DISK = (0, 100, 0, 0)
GROUP, SCREEN, SHADOW = "sg.ResolutionQuality", "r.ScreenPercentage", "sg.ShadowQuality"


def require(ok, message):
    if not ok:
        raise ValueError(message)


def route(phase):
    events = []
    frame = 205

    def emit(command, wait=6, expected=None):
        nonlocal frame
        events.append((frame, command, expected))
        frame += wait

    def keys(sequence):
        for key in sequence.split():
            emit("Genesis.BookRoute " + key, 18 if key in ("Frame", "Enter", "Escape") else 6)

    def tap(key):
        emit("Input.+key " + key, 3)
        emit("Input.-key " + key, 20)

    def probe(label, scale, scene=3):
        for name, value in ((GROUP, scale), (SCREEN, scale), (SHADOW, scene)):
            emit(name, 4, (label, value))

    # Wrap past Exit to Settings, then Audio -> Graphics. The first row
    # is Scene preset. Scale is second. Wrap upwards to Cancel or Apply.
    graphics = "Up Up Enter Down Enter"
    apply = "Up Up Up Enter Escape Escape"
    probe("boot", 100 if phase == "auto" else 0)
    keys(graphics + " Down Frame")
    if phase == "cancel":
        keys("Right Frame")
        probe("draft75", 0)
        keys("Up Up Enter")
        probe("cancelled", 0)
        keys("Enter Down Frame Escape Escape Escape")
    elif phase == "native":
        keys("Right Right Frame " + apply)
        probe("applied85", 85)
        tap("Zero")
        probe("performance", 85, 1)
        tap("F10")
        # No Continue row is actionable on this fresh profile. Cancel starts
        # focused on the picker. Choose the first valley, then close receipt.
        keys("Down Down Enter Down Frame")
        emit("Genesis.BookRoute Enter", 120)
        keys("Frame")
        emit("Genesis.BookRoute Enter", 540)
        probe("landed", 85, 1)
        tap("F10")
        # Restore scene Epic in the same draft to avoid saving the temporary
        # Performance preset. Quick graphics still holds its old 85 snapshot.
        keys(graphics + " Left Down Frame Right Frame " + apply)
        probe("appliedNative", 100)
        for name, scene in (("balanced", 2), ("high", 3), ("restored", 3)):
            tap("Zero")
            probe(name, 100, scene)
    elif phase == "auto":
        keys("Right Frame")
        probe("draftAuto", 100)
        keys(apply)
        probe("appliedAuto", 0)
        tap("F10")
        keys(graphics + " Down Frame Escape Escape Escape")
    elif phase == "restart":
        keys("Escape Escape Escape")
        probe("restartAuto", 0)
    else:
        raise ValueError(phase)
    return events


def check_log(phase, text, profile):
    require("LogExit: Exiting." in text and not re.search(
        r"Fatal error|Ensure condition failed|: Error:|GENESIS_BOOK .*handled=0", text), "unclean exit or input")
    line = next(line for line in text.splitlines() if "LogInit: Command Line:" in line)
    user = re.search(r'(?i)-UserDir=(?:"([^"]+)"|([^"\s]+))', line)
    require(user and Path(user[1] or user[2]).resolve() == profile, "wrong profile")
    for flag in ("unattended", "RenderOffscreen", "WaymarkTest", "SaveToUserDir", "BookRoute", "CoveMenuReview"):
        require(re.search(r"(?i)(?:^|\s)-" + flag + r"(?=\s|$)", line), flag)
    require(not re.search(r"(?i)\s-(NoIni|NoSaveConfig|NoWrite|NoUserSettings)\b", line) and
            not re.search(r'(?i)(?:r\.ScreenPercentage|sg\.ResolutionQuality)\s*(?:=|\s)\s*"?[-+.\d]', line),
            "ini disabled or explicit setter")
    events = route(phase)
    marks = list(re.finditer(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]', text))
    require([(int(m[2]), m[1]) for m in marks] == [(f, c) for f, c, _ in events], "wrong commands or frames")
    samples = {}
    for i, (_, command, expected) in enumerate(events):
        block = text[marks[i].end():marks[i+1].start() if i+1 < len(marks) else len(text)]
        if expected:
            label, value = expected
            found = re.findall(r'(?i)(?<![\w.])' + re.escape(command) + r'\s*=\s*"?([+\-\d.eE]+)', block)
            require(len(found) == 1 and float(found[0]) == value, (label, command, value, found))
            samples.setdefault(label, {})[command] = float(found[0])
        elif command.startswith("Genesis.BookRoute ") and not command.endswith("Frame"):
            key = command.split()[-1]
            require(re.findall(r"GENESIS_BOOK key=(\w+) handled=1", block) == [key], (i, key))
    home = re.findall(r"WAYFINDER_SELECTED ([^\r\n]+)", text)
    expected_home = ["Settings"]
    if phase == "native":
        expected_home += ["Explore Verdant Valleys", "Settings"]
        visits = list(re.finditer(r"VALLEY_RETURN action=(\w+) version=8 id=([A-Fa-f0-9]{32}) digest=([a-f0-9]{8})", text))
        require(len(visits) == 2 and [v[1] for v in visits] == ["saved", "visited"] and
                visits[0][2] == visits[1][2] and visits[0][3] == visits[1][3] == "13780f7c", "wrong Cove return")
        start = next(i for i, event in enumerate(events) if event[2] == ("landed", 85))
        require(text.index("WAYFINDER_SELECTED Explore Verdant Valleys") < visits[0].start() <
                visits[1].start() < marks[start].start(), "travel not complete before scale check")
        require(re.findall(r"GENESIS_GRAPHICS restored shadows=(\d+)", text) == ["3"], "missing preset restore")
    elif phase == "auto":
        expected_home += ["Settings"]
    require(home == expected_home, home)
    return samples


def check(phase, log, profile, prior):
    index = PHASES.index(phase)
    require(profile.name.startswith("BookRoute-") and profile.parent.name == "Tests" and
            profile.resolve() == profile.absolute(), "expected a private BookRoute profile")
    profile = profile.resolve()
    require(bool(prior) == bool(index), "supply previous receipt only after cancel")
    files = [p for target in ("WindowsEditor", "Windows")
             if (p := profile / "Saved/Config" / target / "GameUserSettings.ini").is_file()]
    require(len(files) == 1, "expected one device ini")
    ini = files[0]
    raw = ini.read_bytes()
    data = raw.decode("utf-16" if raw.startswith(b"\xff\xfe") else "utf-8-sig")
    groups = re.findall(r"(?im)^\[ScalabilityGroups\]\s*([^\[]*)", data)
    require(len(groups) == 1, "missing or duplicate scalability groups")
    scale = re.findall(r"(?im)^sg\.ResolutionQuality\s*=\s*(\S+)", groups[0])
    require(len(scale) == 1 and float(scale[0]) == DISK[index], ("disk", phase, scale))
    shots = sorted((profile / "Saved/Screenshots").rglob("ScreenShot*.png"))
    old_count = 0
    if prior:
        receipt = prior.read_bytes()
        prev = json.loads(receipt.decode("utf-16" if receipt.startswith(b"\xff\xfe") else "utf-8-sig"))
        require(prev["phase"] == PHASES[index-1] and prev["ini"] == str(ini) and
                prev["saved"] == DISK[index-1] and prev["log"] != str(log.resolve()) and
                prev["exit_ns"] < log.stat().st_mtime_ns, "wrong restart sequence")
        old_count = prev["screenshots"]
    require(len(shots) == old_count + sum(c.endswith(" Frame") for _, c, _ in route(phase)), "missing or extra shots")
    for shot in shots[old_count:]:
        with shot.open("rb") as stream:
            require(stream.read(8) == b"\x89PNG\r\n\x1a\n", shot)
    samples = check_log(phase, log.read_text(errors="replace"), profile)
    return dict(phase=phase, log=str(log.resolve()), exit_ns=log.stat().st_mtime_ns,
                ini=str(ini), saved=float(scale[0]), sha256=hashlib.sha256(raw).hexdigest(),
                screenshots=len(shots), samples=samples)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("phase", choices=PHASES)
    parser.add_argument("--check", nargs=2, type=Path, metavar=("LOG", "PROFILE"))
    parser.add_argument("--prior", type=Path)
    args = parser.parse_args()
    if args.check:
        print(json.dumps(check(args.phase, *args.check, args.prior), sort_keys=True))
    else:
        events = route(args.phase)
        last = events[-1][0] + 48
        print(f'-ExecCmds="CsvProfile FRAMES={last}" -seconds={math.ceil(last/24)+2}', file=sys.stderr)
        print(",".join(f"{frame}:{command}" for frame, command, _ in events))
