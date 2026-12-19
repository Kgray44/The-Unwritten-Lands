"""Host-side evidence for the standalone two-bay trial. Run Engineering's
JointAudit.py on the reported slot for the independent device and energy checks.
"""
from pathlib import Path
import re
import math
import struct
import sys
import zlib

from CheckMarks import EMPTY, HOST, MAGIC, PIECE, private_slots
from Verify import read, require


def layout(raw, arrival):
    begin = raw.find(MAGIC)
    require(begin >= 0 and raw.count(MAGIC) == 1 and MAGIC not in arrival, "unexpected home record")
    data = raw[begin:begin+179]
    require(len(data) == 179 and data[20] == 2 and
            zlib.crc32(data[:-4]) == int.from_bytes(data[-4:], "little"), "invalid two-bay home")
    world = data[4:20]
    a, b = PIECE.iter_unpack(data[21:-4])
    require(a[1] == b[1] == HOST and a[2] == EMPTY and b[2] == a[0], "broken ownership or connection")
    require(len({world, EMPTY, a[0], b[0]}) == 4, "invalid or duplicate IDs")
    require(a[6:] == (6, a[7], 0, 0, 0) and b[6:] == (12, a[7], 1, 0, 0) and a[7] < 24,
            "incorrect bay kinds, rotation or socket")
    require(all(math.isfinite(q) and abs(q) <= 110000 for row in (a, b) for q in row[3:6]),
            "support outside island coordinate bounds")
    yaw = math.radians(a[7]*15)
    require(math.dist(b[3:6], (a[3]-360*math.sin(yaw), a[4]+360*math.cos(yaw), a[5])) < .2,
            "support separation or height")
    # Bind the device to these exact bay records. Matching IDs alone cannot
    # detect a valid home payload from an earlier layout of the same island.
    start = raw.find(b"IGJ\x01")
    require(start >= 0 and raw.count(b"IGJ\x01") == 1, "missing or duplicate device")
    joint = raw[start:start+224]
    require(len(joint) == 224 and zlib.crc32(joint[:220]) == int.from_bytes(joint[220:], "little"),
            "invalid device envelope")
    device = joint[20:36]
    require(joint[4:20] == world and joint[36:68] == a[0]+b[0] and
            device not in (EMPTY, world, a[0], b[0]), "foreign world, device or support order")
    _, recipe, revision, expected = struct.unpack_from("<4I", joint, 68)
    anchors = b"".join(struct.pack("<16s16s3d3B", *row[1:6], row[7], row[6], row[8]) for row in (a, b))
    require(0 < recipe < 2**31 and 0 < revision < 2**31 and zlib.crc32(anchors) == expected,
            "invalid revision or moved support")
    body = joint[84:220]
    require(body[:38] == b"IGEN\x02\x01"+world+device and
            zlib.crc32(body[:132]) == int.from_bytes(body[132:], "little"), "detached machine record")
    for key in (world, device, a[0], b[0], b"IGJ\x01", b"IGEN\x02\x01"):
        require(key in raw and key not in arrival, "missing or leaked identity or device record")


def check_log(log):
    require("LogExit: Exiting." in log or "Log file closed" in log, "missing Unreal shutdown")
    for fault in ("HOME_RIG FAIL", "HOME_TRIAL FAIL", "Assertion failed:", "Fatal error:", "Ensure condition failed:"):
        require(fault not in log, fault)
    events = [
        "HOME_RIG collision pawn_camera=1",
        "HOME_RIG ordered offer from either bay, stale and occupied refused",
        "HOME_RIG direct clear and empty restore refused while mounted",
        "HOME_RIG checks player object stale foreign reversed duplicate both_guards volume",
        "INGENUITY_JOINT assembled=4 stale_rejected=1 foreign_rejected=1",
        "HOME_RIG saved two supports and 224 rig bytes, stale and foreign records refused",
        "HOME_RIG collision pawn_camera=1",
        "HOME_RIG bad support rolled back with identical device bytes",
        "HOME_RIG collision pawn_camera=1",
        "INGENUITY_JOINT resumed=1 bytes=224 stale_rejected=1",
        "HOME_RIG restored all device bytes and both support IDs before tick",
        "HOME_RIG moving after reload",
        "HOME_RIG collision pawn_camera=0",
        "HOME_RIG PASS step=9"]
    start = 0
    for event in events:
        found = log.find(event, start)
        require(found >= start, f"missing or unordered {event}")
        start = found + len(event)
    motion = re.findall(r"HOME_RIG moving after reload lift_m=(\S+) to (\S+) tank_L=(\S+) to (\S+)", log)
    require(len(motion) == 1, "missing or ambiguous motion sample")
    low, high, start_litres, end_litres = map(float, motion[0])
    require(0 < low < high <= 1.5 and 0 < end_litres < start_litres < 900, "lift stalled or tank failed to drain")
    return motion[0]


if __name__ == "__main__":
    log, folder = map(Path, sys.argv[1:])
    samples = check_log(read(log))
    files, data = private_slots(folder)
    layout(*data)
    print("PASS two connected supports, occupancy, stale request, resumed motion and empty arrival", samples)
    print("Use Ingenuity JointAudit.py for the signed energy balance on", files[0])
