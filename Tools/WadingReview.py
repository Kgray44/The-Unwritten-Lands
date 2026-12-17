"""Check the two fixed-step Wade runs. Image comparison is a separate review."""
import argparse
from pathlib import Path
import re


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def releases(text):
    """Conserve scheduled drops and reject any new emission after recovery."""
    queued = pending = released = cancelled = frames = last = 0
    returned = False
    for line in text.splitlines():
        if "GENESIS_RETURN " in line:
            require(not returned and "nearby=1" in line, "unexpected return")
            returned = True
        elif "GENESIS_BOW_QUEUE" in line:
            entry = re.search(r"GENESIS_BOW_QUEUE count=(\d+) weight=(\d+\.\d+)$", line)
            require(entry and not returned, "out of sequence spray")
            count = int(entry[1])
            require(1 < count <= 52 and float(entry[2]) <= 1., "invalid burst")
            pending += count
            queued += count
        elif "GENESIS_BOW " in line:
            entry = re.search(r"GENESIS_BOW frame=(\d+) released=(\d+) cancelled=(\d+)$", line)
            require(entry, "invalid release")
            frame, emitted, lost = map(int, entry.groups())
            require(frame > last and 0 < emitted+lost <= pending, "duplicate or excessive release")
            require(not (returned and emitted) and not (lost and not returned), "teleport mismatch")
            last = frame
            pending -= emitted+lost
            released += emitted
            cancelled += lost
            frames += int(emitted > 0)
    require(returned and not pending and released, "missing return or incomplete release")
    return dict(queued=queued, released=released, cancelled=cancelled, release_frames=frames)


def walk(text, shadow):
    require(text.count("Log file closed,") == text.count("GENESIS_WADE PASS") == 1 and
            not re.search(r"GENESIS_WADE (FAIL|DEFER)|: Error:|Fatal error|Ensure condition", text),
            "incomplete wade")
    command, = re.findall(r"LogInit: Command Line: (.+)", text)
    args = command.split()
    require(all(args.count(item) == 1 for item in
                "-unattended -WaymarkTest -WadeTest -WadeBow -CoastShots -Deterministic -benchmark -fps=60".split()),
            "missing fixed camera controls")
    require(args.count("-WadeShadow") == int(shadow) and
            text.count("GENESIS_WADE shadows restored") == int(shadow) and
            len(re.findall(r"GENESIS_WADE shadow casters=[1-9]\d*", text)) == int(shadow), "shadow control")
    samples = re.findall(r"GENESIS_WADE bow target=([\d.]+) feet_cm=(-[\d.]+)", text)
    require([float(t) for t, _ in samples] == [45, 65, 85, 100, 110, 130] and
            all(-float(feet) >= float(t) for t, feet in samples), "incomplete depth sweep")
    contacts = re.findall(r"GENESIS_WATERLINE (.+)", text)
    require(contacts and len(contacts) == text.count("GENESIS_BOW_QUEUE"), "contact mismatch")
    return (command.replace(" -WadeShadow", ""), samples, contacts, releases(text))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("regular", type=Path)
    parser.add_argument("shadow", type=Path)
    pair = parser.parse_args()
    base = walk(pair.regular.read_text(errors="replace"), False)
    control = walk(pair.shadow.read_text(errors="replace"), True)
    require(base == control, "camera route or spray records differ")
    print("Matched", len(base[1]), "depths,", len(base[2]), "waterline adjustments,", base[3])
