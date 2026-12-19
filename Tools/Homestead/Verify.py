"""Check Homestead logs and frame inventory. Never inspect a player save or journal."""
import argparse
import re
from statistics import median
import struct
from pathlib import Path


def require(condition, explanation):
    if not condition:
        raise ValueError(explanation)


def verify(text, mode):
    require("LogExit: Exiting." in text or "Log file closed" in text, "missing Unreal shutdown")
    require("HOME_TRIAL FAIL" not in text and "HOME_PAIR FAIL" not in text,
            "trial reported a failure")
    require(all(s not in text for s in ("Fatal error:", "Assertion failed:", "Ensure condition failed:")),
            "Unreal fault in test")
    if mode == "pair":
        checks = [int(i) for i in re.findall(r"HOME_PAIR progress=(\d+)", text)]
        require(checks == list(range(8)), "incomplete or repeated guest sequence")
        require("HOME_PAIR PASS step=8" in text and "GENESIS_JOIN matched" in text, "pair not admitted")
        return None
    if mode == "restart":
        result = re.search(r"HOME_RESTART records=8 crc=([A-Fa-f0-9]{8})", text)
        require(result and "HOME_CHECK restart matches disk bytes" in text and "HOME_TRIAL PASS step=2" in text, "missing restart")
        return result[1]
    milestones = [
        "HOME_START recipe=", "HOME_SITE channel_rejected=1 steep_rejected=1",
        "HOME_CHECK Enter placed and server removed lantern", "HOME_CHECK occupied rejected reason=Clear the footprint first",
        "HOME_CHECK Enter placed tent yaw=15",
        "HOME_CHECK keys cancel occupied stale overlap tent=0.80",
        "HOME_ACTION Stone hearth accepted", "HOME_CHECK camp rebuilt with three stable objects and two lights",
        "HOME_ACTION Stone footing accepted",
        "HOME_ACTION Folded roof accepted", "HOME_ACTION Sliding door accepted",
        "HOME_CHECK entered by movement", "HOME_ACTION Camp table accepted",
        "HOME_CHECK lamp_switch=0", "HOME_CHECK lamp_switch=1",
        "HOME_CHECK corrupt restore rolled back", "HOME_CHECK lamp=1 entities=8 bytes=641",
        "HOME_CHECK active matches disk bytes", "HOME_CHECK waymark returned 8 stable entities", "HOME_TRIAL PASS step=14"
    ]
    at = 0
    for expected in milestones:
        pos = text.find(expected, at)
        require(pos >= 0, f"missing or out of order {expected}")
        at = pos + len(expected)
    require(re.search(r"HOME_CHECK entered by movement frames=[1-9]\d* cover=1\.00", text), "walk not observed")
    result = re.search(r"lamp=1 entities=8 bytes=641 crc=([A-Fa-f0-9]{8})", text)
    require(result, "missing content checksum")
    return result[1]


def camp_controls(text):
    require("EmissiveTexturedMaterial missing usage flag" not in text, "unsupported lantern material")
    expected = (
        "HOME_CONTROL camp chest shortcut and hidden chair refusal",
        "HOME_HEARTH restored=0 faces=392",
        "HOME_HEARTH restored=1 faces=392",
        "HOME_GROUND rotated edge, recovery and removal checked",
        "HOME_CONTROL stale pickup, delayed reply and cancel retained chest bytes",
        "HOME_GLOBE step=91 lit=0 emissive=0",
        "HOME_GLOBE step=92 lit=1 emissive=1",
        "HOME_CONTROL F8 lit, F9 picked, F8 stored, F6 retained lamp",
        "HOME_GLOBE step=100 lit=0 emissive=0",
        "HOME_CONTROL F8 Enter returned same lantern unlit on original platform",
        "HOME_CONTROL F7 Enter turned window onto socket 1",
        "HOME_ENTRY open=0 pulls=2 centre_clear=0",
        "HOME_CONTROL stale Delete rearmed for current revision",
        "HOME_CONTROL single Delete retained door, F8 opened and cancelled removal",
        "HOME_ENTRY open=1 pulls=2 centre_clear=1",
        "HOME_GLOBE step=50 lit=0 emissive=0",
        "HOME_CHECK lamp_switch=0 housing_kept=1",
        "HOME_GLOBE step=51 lit=1 emissive=1",
        "HOME_CHECK lamp_switch=1 housing_kept=1",
        "HOME_GLOBE step=13 lit=1 emissive=1",
        "HOME_TRIAL PASS step=14",
    )
    offset = 0
    for marker in expected:
        index = text.find(marker, offset)
        require(index >= 0 and text.count(marker) == 1, f"missing, duplicate or unordered {marker}")
        offset = index + len(marker)


def frames(text, folder):
    result = []
    size = None
    for n, stamp, step in re.findall(r"HOME_FILM index=(\d+) time=(\d+\.\d+) step=(\d+)", text):
        index, t = int(n), float(stamp)
        require(index == len(result) < 480 and (not result or t > result[-1][0]), "bad capture clock")
        path = folder / f"H01-Motion-{index:04d}.png"
        require(path.is_file() and 32 < path.stat().st_size < 8 * 1024**2, f"missing/oversized frame {index}")
        with path.open("rb") as source:
            header = source.read(24)
            source.seek(-12, 2)
            trailer = source.read(12)
        require(header.startswith(b"\x89PNG\r\n\x1a\n") and trailer[4:8] == b"IEND", "partial PNG")
        dimensions = struct.unpack(">II", header[16:24])
        if size is None:
            size = dimensions
        require(dimensions == size and min(size) >= 480, "unexpected capture dimensions")
        result.append((t, int(step), path))
    require({1, 4, 23, 24, 25, 26, 6, 7, 50, 51, 9, 13}.issubset({row[1] for row in result}), "incomplete film")
    print(f"PASS consistent {size[0]} x {size[1]} PNG capture")
    return result


def read(path):
    require(path.is_file() and path.stat().st_size <= 64 * 1024**2, "log missing or oversized")
    return path.read_text(encoding="utf-8-sig", errors="replace")


if __name__ == "__main__":
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("--solo", type=Path)
    args.add_argument("--camp", action="store_true", help="also require the private camp controls route")
    args.add_argument("--pair", type=Path)
    args.add_argument("--restart", type=Path)
    args.add_argument("--frames", type=Path)
    args.add_argument("--marks", type=Path)
    options = args.parse_args()
    require(options.solo or options.pair, "supply solo or pair evidence")
    require(options.solo or not (options.camp or options.frames or options.restart or options.marks), "need matching solo log")
    if options.solo:
        log = read(options.solo)
        digest = verify(log, "solo")
        print("PASS standalone editor route, received 8 stable records")
        if options.camp:
            camp_controls(log)
            print("PASS camp selection, storage input, removal guards and lantern glass")
        costs = [float(cost) for cost in re.findall(r"HOME_ACTION .+? accepted entries=\d+ elapsed_ms=(\d+\.\d+)", log)]
        require(costs, "missing host action timings")
        print(f"{len(costs)} direct host calls, median {median(costs):.3f} ms, peak {max(costs):.3f} ms")
        if options.restart:
            restart = read(options.restart)
            require(verify(restart, "restart") == digest, "restart payload changed")
            if options.camp:
                require("HOME_GLOBE step=1 lit=1 emissive=1" in restart and
                        "EmissiveTexturedMaterial missing usage flag" not in restart, "missing restart globe")
            print("PASS matching payload across processes")
        if options.marks:
            from CheckMarks import verify_slots
            verify_slots(options.marks, digest)
        if options.frames:
            series = frames(log, options.frames)
            if options.camp:
                require({92, 93, 94, 95, 96, 98, 99, 100}.issubset({row[1] for row in series}),
                        "missing camp interaction frames")
            print(f"PASS {len(series)} recorded samples over {series[-1][0]-series[0][0]:.2f} game seconds")
    if options.pair:
        verify(read(options.pair), "pair")
        print("PASS local listen PIE and guest sequence")
