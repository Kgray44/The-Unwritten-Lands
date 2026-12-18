"""Read-only cross-check for a private H01/IGE01 interrupted-lift proof.

This inspects bounded byte sequences in the test GVAS. It is not a general
SaveGame parser or a replacement for the host's restore and permission tests.
"""
import math
from pathlib import Path
import re
import struct
import sys
import zlib

HOST = struct.pack("<4I", 1, 0, 0, 1)
EMPTY = bytes(16)
PIECE = struct.Struct("<16s16s16s3d5B")
HOME, JOINT = b"HM\x01\x01", b"IGJ\x01"


def require(ok, issue):
    if not ok:
        raise ValueError(issue)


def block(data, marker, length):
    require(data.count(marker) == 1, f"missing or ambiguous {marker}")
    start = data.index(marker)
    result = data[start:start + length]
    require(len(result) == length and zlib.crc32(result[:-4]) == int.from_bytes(result[-4:], "little"),
            f"truncated or invalid {marker} checksum")
    return result


def inspect(raw):
    require(0 < len(raw) <= 65536 and raw.startswith(b"GVAS"), "invalid test container")
    joint = block(raw, JOINT, 224)
    world, device, left, right, digest, version, authored, layout = struct.unpack_from(
        "<16s16s16s16s4I", joint, 4)
    require(len({EMPTY, world, device, left, right}) == 5, "identity collision")
    require(0 < version <= 0x7fffffff and 0 < authored <= 0x7fffffff, "missing recipe or revision")
    start = raw.find(HOME)
    require(0 <= start < len(raw) - 20, "missing home records")
    count = raw[start + 20]
    require(2 <= count <= 96, "missing pair or oversized home")
    home = block(raw, HOME, 25 + PIECE.size * count)
    require(world == home[4:20], "foreign world")
    pieces = {}
    for row in PIECE.iter_unpack(home[21:-4]):
        entity = row[0]
        require(entity not in pieces and entity not in (world, device, EMPTY), "duplicate home ID")
        pieces[entity] = row
    anchors = bytearray()
    for bay in (left, right):
        require(bay in pieces, "missing support")
        _, owner, base, x, y, z, kind, turn, socket, active, _ = pieces[bay]
        require(owner == HOST and kind in (6, 12, 17) and turn < 24 and not active, "invalid support")
        require(all(math.isfinite(q) and abs(q) <= 110000 for q in (x, y, z)), "invalid coordinates")
        anchors.extend(struct.pack("<16s16s3d3B", owner, base, x, y, z, turn, kind, socket))
    require(zlib.crc32(anchors) == layout, "changed mount layout")
    a, b = pieces[left], pieces[right]
    yaw = math.radians(a[7] * 15)
    target = (a[3] - 360 * math.sin(yaw), a[4] + 360 * math.cos(yaw), a[5])
    require(a[7] == b[7] and math.dist(target, b[3:6]) <= .51, "misaligned or swapped supports")

    body = block(joint[84:220], b"IGEN\x02\x01", 136)
    require(body[6:38] == world + device, "foreign machine")
    require(body[38:44] == bytes((4, 4, 3, 0, 0, 0)), "expected full gate, 3:1 and winch")
    fields = struct.unpack_from("<11d", body, 44)
    require(all(map(math.isfinite, fields)), "nonfinite machine")
    upper, lower, stored, speed, angle, height, lost, light, wind, debt, crank = fields
    require(0 < upper < .9 and .1 < lower < 1 and abs(upper + lower - 1) < 1e-9, "water imbalance")
    require(0 < height < 1.5 and 0 < speed <= 9 and abs(height - .1 * angle / 3) < 1e-8,
            "expected an interrupted geared lift")
    require(stored == light == wind == crank == 0 and lost > 0 and 0 <= debt <= 3600,
            "unexpected service or clock state")
    moved = .9 - upper
    released = 9806.65 * moved * (2.3 - moved)
    kinetic = .5 * (3 + 35 * (.1 / 3) ** 2) * speed ** 2
    lifted = 35 * 9.80665 * height
    residual = released - kinetic - lifted - lost
    require(abs(residual) < 1e-7, "energy imbalance")
    return (digest, 1000 * upper, height, speed, residual)


def verify(raw, log):
    digest, litres, height, speed, residual = inspect(raw)
    require("INGENUITY_JOINT assembled=4 stale_rejected=1 foreign_rejected=1" in log, "command checks")
    matches = re.findall(r"INGENUITY_JOINT resumed=1 bytes=224 stale_rejected=1 "
                         r"high_L=(\S+) lift_m=(\S+) rad_s=(\S+) residual_J=(\S+)", log)
    require(matches, "missing resume check")
    for row in matches:
        values = map(float, row)
        require(all(abs(a - b) <= err for a, b, err in
                    zip(values, (litres, height, speed, residual), (6e-7, 6e-9, 6e-9, 1e-7))),
                "saved and resumed quantities differ")
    return f"digest={digest:08x} high_L={litres:.6f} lift_m={height:.8f} rad_s={speed:.8f} residual_J={residual:.3g}"


if __name__ == "__main__":
    slot = Path(sys.argv[1]).resolve(strict=True)
    require(slot.parent.name == "SaveGames" and slot.parent.parent.name == "Saved" and
            any(p.name.startswith("H01Trial-") for p in slot.parents) and
            re.fullmatch(r"Probe_\d+_[a-fA-F0-9]{32}\.sav", slot.name), "private test mark required")
    require(slot.is_file() and slot.stat().st_size <= 65536, "slot size")
    result = verify(slot.read_bytes(), Path(sys.argv[2]).read_text(encoding="utf-8-sig", errors="replace"))
    print("PASS joint byte and resume checks only", result)
