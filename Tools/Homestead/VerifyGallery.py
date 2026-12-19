"""Read one private Gallery mark and its original photograph without exporting the image."""
import math
from pathlib import Path
import re
import struct
import sys
import zlib

from CheckMarks import MAGIC, EMPTY, HOST, PIECE
from Verify import read, require


def confirm(text):
    require("LogExit: Exiting." in text or "Log file closed" in text, "missing Unreal shutdown")
    for fault in ("HOME_TRIAL FAIL", "Assertion failed:", "Fatal error:", "Ensure condition failed:"):
        require(fault not in text, fault)
    events = ["HOME_GALLERY E selected lantern, valid preview",
              "HOME_CHECK Enter placed and server removed lantern",
              "HOME_CHECK Enter placed tent yaw=15", "FIELD_PRINT ok=1",
              "HOME_GALLERY verified camp photograph, camera stowed",
              "HOME_CHECK camp rebuilt with three stable objects", "HOME_CONTROL stale Delete rearmed for current revision",
              "HOME_CHECK entered by movement",
              "HOME_GALLERY cancelled, empty frame and original ledger",
              "HOME_GALLERY wrong_world=1 stale=1",
              "HOME_GALLERY display registered=1 actor_replication=0 surface_replication=0 unchanged=641",
              "HOME_GALLERY saved original home bytes=641 crc=",
              "HOME_GALLERY cleared, ledger unchanged, verified prints=1",
              "HOME_TRIAL PASS step=123"]
    offset = 0
    for event in events:
        found = text.find(event, offset)
        require(found >= offset, f"missing or unordered {event}")
        offset = found + len(event)
    require(text.count("FIELD_PRINT ok=") == 1, "unexpected print count")
    reviews = re.findall(r"HOME_GALLERY (Lantern|Cancel|Display|Clear) stage=(\d+) result=(-?\d+)", text)
    require(reviews == [("Lantern", "3", "2"), ("Cancel", "6", "2"), ("Display", "6", "2"),
                        ("Clear", "6", "2")], "missing or failed menu review")
    matches = re.findall(r"HOME_GALLERY saved original home bytes=641 crc=([a-fA-F0-9]{8})", text)
    require(len(matches) == 1, "missing or ambiguous gallery checksum")
    return int(matches[0], 16)


def inspect(raw, crc):
    require(len(raw) <= 65536 and raw.startswith(b"GVAS") and raw.count(MAGIC) == 1, "missing or duplicated construction payload")
    for term in (b"\x89PNG\r\n\x1a\n", b"ScreenShot", b".lens", b".png", b"PhotoId", b"Photographs-v1"):
        require(term.lower() not in raw.lower() and term.decode("latin-1").encode("utf-16-le").lower() not in raw.lower(),
                "unexpected private field")
    start = raw.index(MAGIC)
    body = raw[start:start+641]
    require(len(body) == 641 and body[20] == 8 and body[4:20] != EMPTY and raw.count(body[4:20]) == 2,
            "bad world or layout")
    require(zlib.crc32(body[:-4]) == int.from_bytes(body[-4:], 'little') == crc, "ledger mismatch")
    records = list(PIECE.iter_unpack(body[21:-4]))
    require([r[6] for r in records] == [6, 8, 9, 8, 10, 7, 4, 25], "incorrect pieces")
    require(len({EMPTY, body[4:20], *(r[0] for r in records)}) == 10 and all(r[1] == HOST for r in records),
            "identity or ownership")
    pad, table, frame = records[0], records[6], records[7]
    require(pad[2] == EMPTY and all(p[2] == pad[0] for p in records[1:7]) and frame[2] == table[0],
            "missing support")
    require(math.dist(table[3:6], (pad[3]+95, pad[4], pad[5])) < .2 and
            math.dist(frame[3:6], (table[3], table[4], table[5]+72)) < .2 and frame[7:] == (12, 0, 0, 0),
            "wrong frame placement or orientation")


def privacy(raw, receipt, leaf, label):
    # FieldDetails::Transfer v1 writes two 32-byte hashes, the print GUID,
    # UTC ticks and the world GUID. Native ReadDetails verifies the BLAKE3 footer.
    require(re.fullmatch(r"ScreenShot[0-9]{1,12}\.png", leaf), "unexpected print name")
    record = struct.Struct("<II32s32s4Iq16sB6d5difii diB")
    require(record.size+32 <= len(receipt) <= 512 and receipt[:8] == struct.pack("<II", 0x46434D31, 1), "lens header")
    fields = record.unpack_from(receipt)
    width, height, climate = fields[-5], fields[-4], fields[-1]
    require(climate in (0, 1) and len(receipt)==record.size+climate*28+32, "invalid receipt length")
    require(0 < width <= 8192 and 0 < height <= 8192 and width*height <= 9*1024**2, "bad dimensions")
    names, pixels, photo_id = receipt[8:40], receipt[40:72], receipt[72:88]
    require(label.lower() == f"{leaf}.{pixels.hex()}.lens".lower() and
            receipt[96:112] == raw[raw.index(MAGIC)+4:raw.index(MAGIC)+20], "wrong source or world")
    require(photo_id != EMPTY and pixels != bytes(32) and names != bytes(32), "missing print identity")
    guid = "".join(f"{word:08x}" for word in struct.unpack("<4I", photo_id))
    require(guid.encode() not in raw.lower() and guid.encode("utf-16-le") not in raw.lower(), "photo GUID text")
    for value in (names, pixels, photo_id):
        require(value not in raw and value.hex().encode() not in raw.lower() and
                value.hex().encode("utf-16-le") not in raw.lower(), "leaked print identifier")
    return width, height


def capture(path):
    require(path.resolve() == path and path.is_file() and 32 < path.stat().st_size <= 32*1024**2, "missing or oversized capture")
    with path.open("rb") as png:
        header = png.read(24)
        png.seek(-12, 2)
        trailer = png.read()
    require(header.startswith(b"\x89PNG\r\n\x1a\n") and header[12:16] == b"IHDR" and trailer[4:8] == b"IEND",
            "invalid or truncated capture")
    return struct.unpack(">II", header[16:24])


def files(saved, crc):
    saved = saved.resolve(strict=True)
    require(saved.name == "Saved" and re.fullmatch(r"H01Trial-Gallery[A-Za-z0-9_-]+", saved.parent.name),
            "expected disposable gallery directory")
    slots = list((saved/"SaveGames").glob("Probe_*.sav"))
    require(len(slots) == 1 and slots[0].resolve() == slots[0] and slots[0].stat().st_size <= 65536, "expected one mark")
    raw = slots[0].read_bytes()
    inspect(raw, crc)
    originals = [p for p in (saved/"Screenshots").glob("**/ScreenShot*.png")
                 if re.fullmatch(r"ScreenShot\d+\.png", p.name)]
    require(len(originals) == 1, "expected one field print")
    photo = originals[0]
    dimensions = capture(photo)
    details = list((saved/"Wayfinder"/"Player0"/"Photographs-v1").glob("*.lens"))
    require(len(details) == 1 and details[0].resolve() == details[0] and
            128 <= details[0].stat().st_size <= 512, "missing or oversized album receipt")
    require(privacy(raw, details[0].read_bytes(), photo.name, details[0].name)==dimensions, "print dimensions changed")
    for name in ("Build", "Lantern", "Cancel", "Display", "Displayed", "Clear", "Cleared"):
        capture(saved / "Screenshots" / f"Gallery{name}.png")
    sizes = {capture(saved / f"H01-Gallery{name}.png") for name in ("Preview", "Empty", "Cancelled", "Displayed", "Cleared")}
    require(len(sizes)==1, "inconsistent world view dimensions")
    print("PASS single original and album receipt, image size", dimensions)
    print("PASS private frame lifecycle, unchanged 641-byte structure payload, no photograph fields")


if __name__ == "__main__":
    log_file, folder = map(Path, sys.argv[1:])
    files(folder, confirm(read(log_file)))
