"""Print an opt-in, editor-only Companion experiment. Never apply a patch or start tracing."""
import argparse
import ast
import difflib
import hashlib
from pathlib import Path
import re
import sys

FILE = "Content/Python/Companion.py"
BLOBS = {"53e1db5988655336438142c20ef456ad5d39f10c",    # 044–046
         "218565f2ae4fcb584c934d4299900fadecc0efe1"}   # 047, without the optional bank audit

SELECT = '''
prelude = None
ready = None

def read_prelude(options):
    tokens = [t.strip('"') for t in options.split()]
    values = [t for t in tokens if t.lower().startswith("-cloudprelude")]
    if not values:
        return None
    required = ("-unattended -CompanionTest -PairAudit -CreekPair -ExpectBalanced -PairedFace "
                "-WindDial -GustDisplay -RainAudit -FaceControls -SwellTest -MeadowAudit "
                "-WaymarkTest -csvGpuStats -csvCategories=GPUMem")
    exclude = ("-CloudBudget -NoCloudShadow -ClearTrial -OpaqueTrial -MoonClouds -PairedMoon "
               "-HoldSun -PairedWind -PairedSun -RainDial -PairBalanced -KeepPIEQuality "
               "-SoilArm -LoamTrial -DepositTrial -SlateStudy -MotionTrace -RainCompact "
               "-ChannelNodes -ChannelFlow -ChannelVerify -ChannelAudit -Deterministic -fps")
    switches = {t.lower().split("=")[0] for t in tokens}
    if (values not in (["-CloudPrelude=0"], ["-CloudPrelude=5"]) or
            not all(tokens.count(t) == 1 for t in required.split()) or
            switches.intersection(exclude.lower().split()) or "-creekflowpair" in options.lower() or
            any(t.endswith(("shot", "shots")) for t in switches)):
        raise RuntimeError("Expected one isolated real-time paired Tempest prelude")
    return int(values[0][-1])
'''

# Stage -1 keeps the original Slate tick and its player-yield and timeout
# checks active. Both diagnostic arms use the same marks and validations.
HOOK = '''            if prelude is not None:
                ready = (host, peer, local, remote, now, time.monotonic(), local.get_actor_location())
                u.log(f"GENESIS_PRELUDE ready delay={prelude}")
                u.SystemLibrary.execute_console_command(host, "Trace.Bookmark TempestReady", local.get_controller())
                if prelude:
                    stage = -1
                    after = now + prelude
                    return
        if stage in (0, -1):
            if prelude is not None:
                elapsed = now - ready[4]
                wall = time.monotonic() - ready[5]
                if (ready[:4] != (host, peer, local, remote) or scene_quality() != [2]*5 or
                        (here-start).length() > 1. or (here-there).length() > 10. or
                        (local.get_actor_location()-ready[6]).length() > 1. or
                        not prelude <= elapsed <= prelude + .55):
                    raise RuntimeError("World, camera owner, start point, timing or quality drift")
                u.log(f"GENESIS_PRELUDE input game={elapsed:.6f} wall={wall:.6f}")
                u.SystemLibrary.execute_console_command(host, "Trace.Bookmark TempestInput", local.get_controller())
                stage = 0
'''


def generate(original):
    raw = original.encode()
    if hashlib.sha1(b"blob %d\0" % len(raw) + raw).hexdigest() not in BLOBS:
        raise ValueError("Review the changed Companion source first")
    code = original
    for token, insert in (("def tick(dt):\n", SELECT+"\ndef tick(dt):\n    global ready\n"),
                          ("    options = u.SystemLibrary.get_command_line()\n",
                           "    options = u.SystemLibrary.get_command_line()\n    prelude = read_prelude(options)\n"),
                          ("            pc.toggle_view()\n", HOOK+"            pc.toggle_view()\n")):
        if code.count(token) != 1:
            raise ValueError("Unexpected Companion state machine")
        code = code.replace(token, insert)
    ast.parse(code)
    return "".join(difflib.unified_diff(original.splitlines(True), code.splitlines(True),
                                        "a/"+FILE, "b/"+FILE))


def check_command(line, seconds):
    tokens = [t.strip('"') for t in line.split()]
    selected = [t for t in tokens if t.lower().startswith("-cloudprelude")]
    if seconds not in (None, 0, 5) or selected != ([] if seconds is None else [f"-CloudPrelude={seconds}"]):
        raise ValueError("Missing or mixed prelude arm")
    if seconds is not None and any(t.lower().split("=")[0] in ("-deterministic", "-fps") for t in tokens):
        raise ValueError("Fixed-step prelude")


def receipt(text, seconds):
    marks = list(re.finditer(r"GENESIS_PRELUDE[^\r\n]*", text))
    if seconds is None and not marks:
        return None
    if len(marks) != 2 or seconds not in (0, 5):
        raise ValueError("Missing or stale prelude evidence")
    start = text.index("Capture started. CSV ID:")
    match = re.fullmatch(r"GENESIS_PRELUDE input game=(\d{1,2}\.\d{6}) wall=(\d{1,2}\.\d{6})",
                         marks[1].group().strip())
    if (not match or marks[0].group().strip() != f"GENESIS_PRELUDE ready delay={seconds}" or
            not text.index("GENESIS_PAIR joined ") < marks[0].start() < marks[1].start() < start):
        raise ValueError("Unexpected prelude sequence")
    game, wall = map(float, match.groups())
    if not seconds <= game <= seconds+.55 or wall > 42 or (seconds and not wall):
        raise ValueError("Prelude out of range")
    return dict(requested_s=seconds, elapsed_game_s=game, elapsed_wall_s=wall, trace_verified=None)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, required=True)
    args = parser.parse_args()
    try:
        sys.stdout.buffer.write(generate((args.root / FILE).read_text(encoding="utf8")).encode())
    except (OSError, ValueError):
        parser.error("Expected the reviewed Companion source from 044 through 047")
