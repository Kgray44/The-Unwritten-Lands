"""Reconcile private screenshots with a visual route. No frame-rate evidence.

Use the engine's original PNGs. Compare the camera path to a separate pass.
CSV views and Shot requests can differ from the output image by a render frame.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct
import zlib

from .PlayEvidence import observations, require
from .PlayRoute import read


def png(data):
    require(data.startswith(b"\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR") and
            data[16:24] == struct.pack(">II", 2560, 1600), "Wrong native image")
    pos, pixels = 8, False
    while pos + 12 <= len(data):
        length, kind = struct.unpack_from(">I4s", data, pos)
        end = pos+length+8
        require(end+4 <= len(data) and zlib.crc32(data[pos+4:end]) == struct.unpack_from(">I", data, end)[0],
                "Incomplete PNG")
        pos = end+4
        if kind == b"IDAT" and length:
            pixels = True
        if kind == b"IEND":
            require(not length and pixels and len(data) == pos, "Unexpected PNG tail")
            return hashlib.sha256(data).hexdigest()
    raise ValueError("Missing PNG end")


def witnesses(root, label):
    data = observations(root, label, pictures=True)
    require(data["timing"] is None, "No timing from pictures")
    record = read(root / "Evidence" / (label+".json"))
    schedule = [(i, cmd) for i,cmd in record["events"] if cmd in ("Shot", "Input.+key LeftMouseButton")]
    if data["route"] == "finder":
        log = (root/"Evidence"/(label+".log")).read_text(encoding="utf-8", errors="replace")
        require(re.findall(r"FIELD_PRINT ok=\d size=\d+x\d+", log) == ["FIELD_PRINT ok=1 size=2560x1600"],
                "Field print not verified")
    folder = root/"Tests"/label/"Saved/Screenshots/Windows"
    pics = sorted(folder.glob("*.png"))
    require(len(pics) == len(schedule) and pics, "Missing or extra shot")
    result = []
    for n, (file, (frame, cmd)) in enumerate(zip(pics, schedule)):
        require(file.name == f"ScreenShot{n:05}.png" and file.stat().st_size <= 20<<20, "PNG order or size")
        result.append(dict(index=n, request=frame, shutter=cmd != "Shot", sha256=png(file.read_bytes())))
    if record["args"].get("reel"):
        require([r["request"] for r in result] == list(range(250,310)) and
                len({r["sha256"] for r in result}) == 60, "Incomplete turn")
    data["pictures"] = result
    return data


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("label")
    args = parser.parse_args()
    report = witnesses(args.root, args.label)
    report.pop("eye")
    print(json.dumps(report, allow_nan=False))
    raise SystemExit(2 if report["checks"]["issues"] else 0)
