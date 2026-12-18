"""Print a v7 Windward diagnostic patch for Core. Never starts Unreal or edits a checkout."""
import argparse
import difflib
from hashlib import sha1
import sys

from . import ObserverPatch, KeyPatch, StagePatch, PlantPatch

SOURCE = "Content/Python/Companion.py"
PIN = "df3fff66208fd6f32847e5405a000fdd2293159d"
MODES = {"observer": ObserverPatch, "keys": KeyPatch, "stages": StagePatch, "plants": PlantPatch}


def companion(text):
    data = text.encode("utf8")
    if sha1(b"blob %d\0" % len(data)+data).hexdigest() != PIN:
        raise ValueError("Review changed companion route")
    # Keep persistent obstacles in the initial comparison. Compare moving
    # grass separately after crossing, and restore the swash/creek witnesses.
    for old, count in (("in (2,3,4,5,6):", 2), ("in (3,4,5,6):", 1)):
        if text.count(old) != count:
            raise ValueError("Changed terrain checks")
        text = text.replace(old, old[:-2]+",7):")
    compile(text, SOURCE, "exec")
    return text


def patch(mode, root=ObserverPatch.ViewTrial.ROOT):
    if StagePatch.verify_sources(root) != "windward7":
        raise ValueError("Expected the current Windward survey source")
    with (root/SOURCE).open("rb") as handle:
        before = handle.read(131073).replace(b"\r\n", b"\n").decode("utf8")
    after = companion(before)
    # Use route-only in an uninstrumented control. Every other mode
    # contains the same three-line change and its full observer patch.
    base = "" if mode == "route" else MODES[mode].patch(root)
    return base+"".join(difflib.unified_diff(before.splitlines(True), after.splitlines(True),
                                            "a/"+SOURCE, "b/"+SOURCE))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=["route", *MODES])
    args = parser.parse_args()
    sys.stdout.buffer.write(patch(args.mode).encode("utf8"))
