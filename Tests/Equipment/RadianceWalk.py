"""R1 leased standalone editor routes. Emit arguments only, never launch Unreal.

Run with python -B, a new BookRoute-* test directory and the normal Core
offscreen flags. Omit both -Motion* and -RadianceReview for clean timings.
"""
import argparse
from pathlib import Path
import math
import re
import struct
import sys

TESTS = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(TESTS/"Ingenuity"), str(TESTS/"Verdant"), str(TESTS.parent/"Tools/Radiance")]
from Workshop import check_meter, route
from Cove import book_route

WINDOW = {"RQ01": (958, 288), "RQ01Stop": (958, 288), "RQ03": (952, 368), "RQ02": (1230, 288)}


# Keep the Workshop route and its final duration unchanged. Use the quiet
# interval before BenchHandle to hold the deleted state for 96 ticks at 24 Hz.
WIRE_HOLD = 96
WIRE_FIRST = 975
WINDOW["RQ03Hold"] = (WIRE_FIRST, WIRE_HOLD + 4)
WINDOW["RQ06"] = (960, 240)
SKY = ((912,"SkyAim"), (992,"SkyDrift"), (1040,"SkyTurn"), (1088,"SkyStop"), (1152,"SkyRestore"))


def read(commands):
    for item in commands.split(","):
        frame, command = item.split(":", 1)
        if command not in ("Shot", "Genesis.BookRoute Frame", "Genesis.BookRoute BenchFrame"):
            yield int(frame), command


def bench(hold=False):
    # Retain real pointer actions and topology checks. Delay any camera cut
    # until after the overload and first brake. Do not enter the refit lens.
    skip = {"BenchSide", "BenchFront", "BenchRefit", "BenchBack", "BenchWire"}
    restored = False
    for frame, cmd in read(route(handle=True, branches=True)):
        action = cmd.split()[-1]
        if restored and (action in skip or action == "BenchRestored"):
            continue
        if action == "BenchRestored":
            restored = True
        if action == "BenchLoft0" and restored:
            yield 1255, "Genesis.BookRoute BenchSide"
            yield 1289, "Genesis.BookRoute BenchFront"
        if hold and action in ("BenchUndo", "BenchRestored"):
            frame += WIRE_HOLD - 12
        yield frame + (72 if restored and frame >= 1262 else 0), cmd
        if action == "BenchExit":
            break


def woods(switch, stop=False):
    for frame, cmd in read(book_route("menu", "Wildwood")):
        if frame >= 820:
            break
        yield frame + (120 if frame >= 279 else 0), cmd
    # Default rear view. Record actual wind and movement before crediting
    # crosswind or reversal. No teleport, forced pose or synthetic cloth.
    keys = [(993, 994, "Y"), (1049, 1136, "LeftShift"),
            (1050, 1090, "W"), (1091, 1135, "S")]
    # This arm holds the camera behind the cloak during deceleration.
    if stop:
        keys = keys[:1] + [(1049, 1091, "LeftShift"), (1050, 1090, "W")]
    if switch:
        keys += [(1232, 1250, "LeftAlt"), (1234, 1245, "MouseX 14"),
                 (1264, 1265, "V"), (1296, 1297, "V"), (1328, 1329, "B"),
                 (1352, 1407, "RightMouseButton"), (1444, 1445, "B")]
    yield from sorted((f, f"Input.{edge}key {key if edge == '+' else key.split()[0]}") for down, up, key in keys
                      for f, edge in ((down, "+"), (up, "-")))


def sequence(scene):
    items = list(bench(scene == "RQ03Hold") if scene in ("RQ03", "RQ03Hold")
                 else woods(scene == "RQ02", scene == "RQ01Stop"))
    if scene == "RQ06":
        items = [(f,c) for f,c in items if f < SKY[0][0]]
        items.extend((f,"Genesis.BookRoute "+cmd) for f,cmd in SKY)
    frames = [frame for frame, _ in items]
    if frames != sorted(set(frames)):
        raise ValueError("Ambiguous CSV edge")
    return ",".join(f"{f}:{cmd}" for f, cmd in items)


def check_actions(scene, text):
    if "LogExit: Exiting" not in text or re.search(r"Ensure condition failed|Fatal error|: Error:|MOTION_CONFLICT", text):
        raise ValueError("Unclean or interrupted run")
    if scene in ("RQ03", "RQ03Hold"):
        expected = re.findall(r"Genesis.BookRoute (Bench\w+)", sequence(scene))
        actual = re.findall(r"BENCH_REVIEW command=(Bench\w+) accepted=(\d+)", text)
        if actual != [(cmd, "1") for cmd in expected] or text.count("BENCH_WIRING lamps=3 branches=3 wires=7") != 1:
            raise ValueError("Bench action, restoration or topology missing")
        check_meter(text, 2)
    elif scene == "RQ06":
        rows = re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]', text)
        if ("UPLANDS digest=845b1ddb " not in text or "REGION_REJECT" in text or
            ",".join(f"{f}:{cmd}" for cmd,f in rows) != sequence(scene)):
            raise ValueError("Sky route or world changed")
    elif "UPLANDS digest=845b1ddb " not in text or "GENESIS_WIND rising=" not in text:
        raise ValueError("Wildwood or wind change missing")


def check_capture(scene, text, size):
    check_actions(scene, text)
    start, count = WINDOW[scene]
    frames = list(range(start, start+count))
    if list(map(int, re.findall(r"MOTION_REQUEST frame=(\d+)", text))) != frames:
        raise ValueError("Discontinuous requests")
    def records(name, index):
        rows = {}
        for line in re.findall(rf"\b{name} ([^\r\n]+)", text):
            row = dict(re.findall(r"(\w+)=([^\s]+)", line))
            f = int(row[index])
            if start <= f < start+count:
                if f in rows:
                    raise ValueError(f"Ambiguous {name} frame {f}")
                rows[f] = row
        return rows
    host, views = records("MOTION_HOST", "f"), records("RAD_VIEW", "f")
    if sorted(host) != frames or sorted(views) != frames:
        raise ValueError("Missing host or final view in capture")
    for f in frames:
        if tuple(map(int, views[f]["output"].split(",")[2:])) != size:
            raise ValueError(f"Unexpected output {f}")
    print("Measured primary, output, AA, final blur", sorted(set(
        (r["primary"], r["output"], r["aa"], r["blur"]) for r in views.values())))
    if scene == "RQ03Hold":
        # Exactly the regular route with a later Undo and restoration check.
        rows = re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]', text)
        if ",".join(f"{f}:{cmd}" for cmd,f in rows) != sequence(scene):
            raise ValueError("Changed Workshop hold schedule")
        from LeadAfter import controls
        info = controls(text)
        if (info["delete"],info["undo"]) != (start+4,start+count) or info["switches"] is None:
            raise ValueError("Missing or shifted Workshop hold")
        import Exposure
        Exposure.analyse(text,start,count,"wire")
    if scene in ("RQ03", "RQ03Hold"):
        if any(r["view"] != "1" for r in host.values()):
            raise ValueError("Workshop camera lost")
    if scene == "RQ02":
        switches = [r["first"] for r in host.values()]
        phases = [r["kit"] for r in host.values()]
        if max(abs(float(r["yaw"])-float(host[start]["yaw"])) for r in host.values()) < 5:
            raise ValueError("Missing orbit")
        if "1" not in switches or switches[-1] != "0" or "4" not in phases or phases[-1] != "0":
            raise ValueError("Missing perspective or finder handoff")
    if scene in ("RQ01", "RQ01Stop"):
        def along(f):
            r = host[f]
            yaw = math.radians(float(host[start]["yaw"]))
            return float(r["vx"])*math.cos(yaw) + float(r["vy"])*math.sin(yaw)
        forward = max(map(along, range(1053,1090)))
        reverse = min(map(along, range(1096,1135)))
        rest = max(math.hypot(float(host[f]["vx"]),float(host[f]["vy"])) for f in frames[-24:])
        print("Forward, reverse and final speed (cm/s)", forward, reverse, rest)
        if scene == "RQ01Stop":
            if reverse < -5 or max(abs(along(f)) for f in range(1135,1246)) > 5:
                raise ValueError("Rear stop requires no reversal and a settled pawn")
            if any(abs(math.remainder(float(r["yaw"])-float(host[start]["yaw"]),360.))>1 for r in host.values()):
                raise ValueError("Rear stop camera rotated")
        elif reverse >= -430:
            raise ValueError("Reversal missing")
        if forward <= 430 or rest > 5 or any(r["view"] != "0" or r["first"] != "0" for r in host.values()):
            raise ValueError("Walk direction, stop or third person missing")
        wind = records("MOTION_CLOTH", "f")
        yaw = math.radians(float(host[start]["yaw"]))
        cross = [abs(float(r["wy"])*math.cos(yaw)-float(r["wx"])*math.sin(yaw))
                 for f,r in wind.items() if f < 1049]
        if not cross or max(cross) < 1:
            raise ValueError("No measurable lateral wind during standing interval")
        print("Standing peak lateral wind (cm/s)", max(cross))
    if scene == "RQ06":
        from CloudFrames import inspect
        print("Sky material check", inspect(text, SKY, host, views, records("RAD_CLOUD_MID","f"),
                                            records("RAD_CLOUD_EYE","f"), records("RAD_METER","f")))
    return host, views


def compare_blur(control, candidate):
    """Reject mismatched captures before comparing their images or GPU samples."""
    a, b = control
    c, d = candidate
    if not a or a.keys() != c.keys() or a.keys() != b.keys() or a.keys() != d.keys():
        raise ValueError("Mismatched frame sets")
    changed = []
    for f, left in a.items():
        right = c[f]
        if left["trial"] != "0" or right["trial"] != "1":
            raise ValueError(f"Wrong control or treatment at {f}")
        for k in ("view", "saved", "reduced", "first", "kit", "weight"):
            if left[k] != right[k]:
                raise ValueError(f"Different {k} at {f}")
        for k in ("primary", "secondary", "output", "target", "aa", "method", "historyPct",
                  "dynamic", "dpi", "mode", "hdr", "cut", "fov", "blurShow", "blurQuality",
                  "dofShow", "dofQuality", "focus", "iris", "evBias"):
            if b[f][k] != d[f][k]:
                raise ValueError(f"Different rendered {k} at {f}")
        old, new = float(b[f]["blur"]), float(d[f]["blur"])
        if not math.isfinite(old) or not math.isfinite(new):
            raise ValueError("Invalid amount")
        effective = old
        if right["view"] in ("0", "1"):
            saved = int(right["saved"])
            effective = 0 if saved < 0 or right["reduced"] == "1" else saved/100
        if not math.isclose(new, effective, abs_tol=.0001):
            raise ValueError(f"Final blur {new} expected {effective} at {f}")
        if not math.isclose(old, new, abs_tol=.0001):
            changed.append(f)
    print(f"Matched camera settings, final blur changed on {len(changed)}/{len(a)} frames.")
    if not changed:
        print("No treatment difference. Cannot attribute any visual change to blur.")
    return changed


def verify(directory, scene, size):
    """Structural check only. No conclusions about camera, motion or cadence."""
    start, count = WINDOW[scene]
    paths = [directory/f"Motion{f:05d}.png" for f in range(start, start+count)]
    if sorted(directory.glob("Motion*.png")) != paths:
        raise ValueError("Missing or unexpected frame in capture")
    for path in paths:
        with path.open("rb") as stream:
            head = stream.read(24)
            stream.seek(-12, 2)
            tail = stream.read()
        if (head[:8] != b"\x89PNG\r\n\x1a\n" or head[12:16] != b"IHDR" or
                struct.unpack(">II", head[16:]) != size or tail[4:8] != b"IEND"):
            raise ValueError(f"Check {path}")
    print(f"{count} consecutive PNG containers at {size}, visual review pending")


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("scene", choices=WINDOW)
    p.add_argument("--frames", action="store_true")
    p.add_argument("--verify", type=Path)
    p.add_argument("--log", type=Path)
    p.add_argument("--control", type=Path, help="matched baseline log for a blur comparison")
    p.add_argument("--size", type=int, nargs=2, default=(1280, 720))
    args = p.parse_args()
    if args.verify:
        if not args.log:
            p.error("--verify requires --log from the same diagnostic run")
        run = check_capture(args.scene, args.log.read_text(errors="replace"), tuple(args.size))
        verify(args.verify, args.scene, tuple(args.size))
        if args.control:
            control = check_capture(args.scene, args.control.read_text(errors="replace"), tuple(args.size))
            compare_blur(control, run)
    else:
        if args.frames:
            first, length = WINDOW[args.scene]
            flags = f"-MotionStart={first} -MotionCount={length}"
            if args.scene == "RQ06":
                flags += " -RadianceReview -RadianceCloudEdit -VerdantRoam -RadianceField -RadianceClarity -RadianceCloudEV=-4.5"
            if args.scene == "RQ03Hold":
                flags += (f" -RadianceField -RadianceLightWire -RadianceLightStart={first}"
                          f" -RadianceLightCount={length}")
            print(flags)
        print(sequence(args.scene))
