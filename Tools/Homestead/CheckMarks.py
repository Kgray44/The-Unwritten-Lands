"""Cross-check the two disposable private test slots, independent of Unreal's reader."""

import math
import re
import struct
import zlib
from pathlib import Path

MAGIC = b"HM\x01\x01"
EMPTY = bytes(16)
HOST = struct.pack("<4I", 1, 0, 0, 1)
PIECE = struct.Struct("<16s16s16s3d5B")


def check(condition, reason):
    if not condition:
        raise ValueError(reason)


def check_cabin(data, digest):
    check(len(data) == 641 and data.startswith(MAGIC) and data[20] == 8, "unknown cabin payload")
    world = bytes(data[4:20])
    check(world != EMPTY, "empty world GUID")
    footer, = struct.unpack("<I", data[-4:])
    check(zlib.crc32(data[:-4]) == footer == int(digest, 16), "disk and live record checksums differ")
    seen = {world, EMPTY}
    ids = []
    # Catalogue number, local offset, socket, use state, support index.
    layout = [
        (6, (0, 0, 0), 0, 0, None),
        (8, (171, 0, 0), 0, 0, 0),
        (9, (0, 171, 0), 1, 0, 0),
        (8, (0, -171, 0), 3, 0, 0),
        (10, (0, 0, 260), 0, 0, 0),
        (7, (-171, 0, 0), 2, 1, 0),
        (4, (87, 75, 0), 0, 0, 0),
        (0, (87, 75, 72), 0, 1, 6),
    ]
    for index, expected in enumerate(layout):
        entity, builder, support, x, y, z, kind, turn, socket, active, finish = PIECE.unpack_from(
            data, 21 + index * PIECE.size)
        check(entity not in seen and builder == HOST, "duplicate identity or unexpected author")
        seen.add(entity)
        ids.append(entity)
        expected_kind, offset, side, state, parent = expected
        check((kind, turn, socket, active, finish) == (expected_kind, side * 6, side, state, 0),
              f"incorrect kind, orientation or use state at record {index}")
        check(support == (EMPTY if parent is None else ids[parent]), f"incorrect support at record {index}")
        if index == 0:
            centre = (x, y, z)
        check(math.dist((x, y, z), [v+d for v, d in zip(centre, offset)]) < 0.2,
              f"incorrect placement at record {index}")
    return world


def private_slots(folder: Path):
    path = folder.resolve(strict=True)
    check(path.name == "SaveGames" and path.parent.name == "Saved" and
          any(re.fullmatch(r"H01Trial-[A-Za-z0-9_-]+", p.name) for p in path.parents),
          "only isolated H01Trial SaveGames folders allowed")
    slots = sorted(path.glob("Probe_*.sav"))
    check(len(slots) == 2, "expected exactly two private test slots")
    data = []
    for slot in slots:
        check(re.fullmatch(r"Probe_\d+_[a-fA-F0-9]{32}\.sav", slot.name) and
              slot.resolve() == slot and slot.is_file() and 0 < slot.stat().st_size <= 65536,
              "invalid or oversized private slot")
        raw = slot.read_bytes()
        check(raw.startswith(b"GVAS"), "unexpected private slot container")
        data.append(raw)
    return slots, data


def verify_slots(folder: Path, digest: str):
    _, (original, arrival) = private_slots(folder)
    check(original.count(MAGIC) == 1 and MAGIC not in arrival, "payload missing or leaked across islands")
    start = original.index(MAGIC)
    world = check_cabin(original[start:start+641], digest)
    check(original.count(world) == 2 and world not in arrival, "world identity is not isolated")
    print("PASS private GVAS slots, exact cabin layout, supports, open door, active table light and separate arrival")
