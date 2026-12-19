"""R1 leased standalone editor routes. Emit arguments only, never launch Unreal.

Run with python -B, a new BookRoute-* test directory and the normal Core
offscreen flags. Omit both -Motion* and -RadianceReview for clean timings.
"""
import argparse
from pathlib import Path
import struct
import sys

TESTS = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(TESTS/"Ingenuity"), str(TESTS/"Verdant")]
from Workshop import route
from Cove import book_route

WINDOW = {"RQ01": (958, 288), "RQ03": (952, 368), "RQ02": (1230, 288)}


def read(commands):
    for item in commands.split(","):
        frame, command = item.split(":", 1)
        if command not in ("Shot", "Genesis.BookRoute Frame", "Genesis.BookRoute BenchFrame"):
            yield int(frame), command


def bench():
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
        yield frame + (72 if restored and frame >= 1262 else 0), cmd
        if action == "BenchExit":
            break


def woods(switch):
    for frame, cmd in read(book_route("menu", "Wildwood")):
        if frame >= 820:
            break
        yield frame + (120 if frame >= 279 else 0), cmd
    # Default rear view. Record actual wind and movement before crediting
    # crosswind or reversal. No teleport, forced pose or synthetic cloth.
    keys = [(993, 994, "Y"), (1049, 1136, "LeftShift"),
            (1050, 1090, "W"), (1091, 1135, "S")]
    if switch:
        keys += [(1242, 1243, "V"), (1280, 1281, "V"), (1320, 1321, "C"),
                 (1352, 1407, "RightMouseButton"), (1444, 1445, "C")]
    yield from sorted((f, f"Input.{edge}key {key}") for down, up, key in keys
                      for f, edge in ((down, "+"), (up, "-")))


def sequence(scene):
    items = list(bench() if scene == "RQ03" else woods(scene == "RQ02"))
    frames = [frame for frame, _ in items]
    if frames != sorted(set(frames)):
        raise ValueError("Ambiguous CSV edge")
    return ",".join(f"{f}:{cmd}" for f, cmd in items)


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
    p.add_argument("--size", type=int, nargs=2, default=(1280, 720))
    args = p.parse_args()
    if args.verify:
        verify(args.verify, args.scene, tuple(args.size))
    else:
        if args.frames:
            first, length = WINDOW[args.scene]
            print(f"-MotionStart={first} -MotionCount={length}")
        print(sequence(args.scene))
