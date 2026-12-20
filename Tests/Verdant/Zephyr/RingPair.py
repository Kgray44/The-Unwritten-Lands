"""Compare two real 24 Hz downstream films. Both use M_LeafRing.
Add -ZephyrLeafStill only to the first. Never resync or register frames.
"""
import argparse
from pathlib import Path
import re
from LeafRing import check, check_graph, need


def records(text, still):
    cmd, = re.findall(r"LogInit: Command Line: (.+)", text)
    flags = cmd.split()
    need(flags.count("-ZephyrLeafStill") == int(still) and
         flags.count("-ZephyrLeafRing") == 1, "wrong material comparison")
    check(text, True)
    events = re.findall(r"ZEPHYR_LEAF_RING (.+)", text)
    suffix = " applied=1 amplitude=" + str(int(not still))
    need(events and all(e.endswith(suffix) for e in events), "missing material readback")
    # Require identical timing, surface and velocity for all releases
    # through the hold, even those outside the lens.
    track = re.findall(r"ZEPHYR_(?:CROWN|FALL|BRANCH_VIEW|INCOMING|STRAND|BANK) .+", text)
    return track, [e[:-len(suffix)] for e in events]


def compare(control, trial):
    before, quiet = records(control, True)
    after, pulses = records(trial, False)
    need(before == after, "different leaf history")
    need(quiet == pulses, "different arrival or carry")
    print("matched", len(before), "samples and", len(pulses), "contacts")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("control", type=Path)
    parser.add_argument("trial", type=Path)
    args = parser.parse_args()
    check_graph()
    compare(args.control.read_text("utf8"), args.trial.read_text("utf8"))
