"""Replay the exact Core discharge change in a disposable x64 MSVC fixture."""
import argparse
from hashlib import sha1
from pathlib import Path
import statistics
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[4]
SOURCE = Path("Source/UnwrittenLands")
HEADER = "CoastDischarge.h"
ORIGINAL = "1de5b5ed454e863fb042f887521228b011cb27e7"
CACHED = "6f6c64738adaef2d2454b4ab786da82c36b87660"
SHARED = {
    "CoastRill.h": "a108adae245cef6978858e8f5cef9b8d9cb4d8a2",
    "CoastCreek.h": "6d0cb85a47ee8502f3664dbb6f55122f5c69d026",
    "CoastLandform.h": "fd46b732604d1348fdbd5c9142e79f29edf84a59",
    "CoastDrainage.h": "10ae23d6c0c17b2b17c3e9f9c69b5dbff63ca1be",
    "CoastCurrent.h": "1a93548ab943f1f9aded705b4ebb50ed79001b80",
    "CoastBends.h": "28466c1dd1514ee145483a267784daec86828c2d",
    "CoastField.h": "cf2f2683e4d76e68421bdfd88f98582a8a005790",
    "Performance/Reach/Terms.h": "fe959ebc4f6da0a1e53240ccb6381a441cac179f",
}


def validate(data, expected):
    raw = data.replace(b"\r\n", b"\n")
    if sha1(b"blob %d\0" % len(raw)+raw).hexdigest() != expected:
        raise ValueError("Review changed flow inputs")
    return raw


def read(path, expected):
    with path.open("rb") as stream:
        data = stream.read(128*1024+1)
    if len(data) > 128*1024:
        raise ValueError("Oversized fixture input")
    return validate(data, expected)


def prepare(directory, *, candidate_root=None, broken=False):
    # Use local Git objects when available. No checkout, asset or engine writes.
    def blob(key):
        return validate(subprocess.check_output(["git", "--no-lazy-fetch", "cat-file", "blob", key],
                                                cwd=ROOT, timeout=10), key)

    for name, key in SHARED.items():
        target = directory/name
        target.parent.mkdir(parents=True, exist_ok=True)
        ref = read(ROOT/SOURCE/name, key)
        if candidate_root is not None:
            read(candidate_root/SOURCE/name, key)
        target.write_bytes(ref)
    before = blob(ORIGINAL)
    after = read(candidate_root/SOURCE/HEADER, CACHED) if candidate_root is not None else blob(CACHED)
    if after.count(b"struct Discharge") != 1:
        raise ValueError("Ambiguous type rename")
    after = after.replace(b"struct Discharge", b"struct CachedDischarge")
    if broken:
        # Prove parity notices a subtly changed gain on an uncapped station.
        if after.count(b"<=Cap ? gain :") != 1:
            raise ValueError("Negative control unavailable")
        after = after.replace(b"<=Cap ? gain :", b"<=Cap ? gain*1.000001 :")
    (directory/"Original.h").write_bytes(before)
    (directory/"Cached.h").write_bytes(after)


def build(directory):
    source = Path(__file__).with_name("Replay.cpp").resolve()
    subprocess.run(["cl.exe", "/nologo", "/O2", "/std:c++20", "/EHsc", "/fp:precise", "/W4", "/WX",
                    "/I"+str(directory), str(source)],
                   cwd=directory, check=True, timeout=45)
    return directory/"Replay.exe"


def summarize(output):
    pairs = [line.split() for line in output.splitlines() if line.startswith("pair ")]
    if [int(row[1]) for row in pairs] != list(range(12)):
        raise ValueError("Missing alternating pairs")
    before, after = zip(*[tuple(map(float, row[2:])) for row in pairs])
    a, b = map(statistics.median, (before, after))
    print(f"Original {a:.4f} ms [{min(before):.4f}, {max(before):.4f}]")
    print(f"Proposed {b:.4f} ms [{min(after):.4f}, {max(after):.4f}]")
    print(f"Difference of medians {a-b:.4f} ms, {(1-b/a)*100:.2f}% of original")
    print(f"Median within-pair difference {statistics.median(x-y for x,y in zip(before,after)):.4f} ms")
    print(f"Lower proposed time in {sum(x>y for x,y in zip(before,after))} of 12 pairs")


def run(*, timing=False, broken=False, scratch=None, candidate_root=None):
    with tempfile.TemporaryDirectory(dir=scratch) as d:
        directory = Path(d).resolve()
        prepare(directory, broken=broken, candidate_root=candidate_root)
        exe = build(directory)
        args = ["--pairs"] if timing else []
        proc = subprocess.run([str(exe), *args], cwd=directory, text=True, capture_output=True, timeout=35)
        if broken:
            if proc.returncode != 1 or proc.stderr.strip() != "FAIL gain":
                raise ValueError("Failed to detect changed gain")
            print("PASS rejected modified gain")
            return
        print(proc.stdout, end="")
        if proc.returncode:
            raise ValueError(proc.stderr)
        if timing:
            summarize(proc.stdout)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    arm = cli.add_mutually_exclusive_group()
    arm.add_argument("--timing", action="store_true")
    arm.add_argument("--negative", action="store_true")
    cli.add_argument("--candidate-root", type=Path, help="Reviewed local Core source if the new blob is unavailable")
    cfg = cli.parse_args()
    run(timing=cfg.timing, broken=cfg.negative, candidate_root=cfg.candidate_root)
