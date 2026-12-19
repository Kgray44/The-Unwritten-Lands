"""Memory-only host decoder fixtures, independent of an editor run."""
import math
import struct
import unittest
import zlib

from CheckMarks import EMPTY, HOST, MAGIC, PIECE
from VerifyJoint import layout


def seal(data):
    return data + struct.pack("<I", zlib.crc32(data))


def bays(turn, support=bytes([2])*16, span=360., lift=0.):
    world, left, right = (bytes([i])*16 for i in (1, 2, 3))
    yaw = math.radians(15*turn)
    raw = (MAGIC + world + b"\x02" +
           PIECE.pack(left, HOST, EMPTY, 90, 20, 1200, 6, turn, 0, 0, 0) +
           PIECE.pack(right, HOST, support, 90-span*math.sin(yaw), 20+span*math.cos(yaw),
                      1200+lift, 12, turn, 1, 0, 0))
    # This synthetic body tests the host envelope only. JointAudit checks
    # the actual hydraulic state independently on a native interrupted lift.
    device = bytes([4])*16
    anchors = b"".join(struct.pack("<16s16s3d3B", *row[1:6], row[7], row[6], row[8])
                       for row in PIECE.iter_unpack(raw[21:]))
    machine = seal(b"IGEN\x02\x01"+world+device+bytes(94))
    head = b"IGJ\x01"+world+device+left+right+struct.pack("<4I", 1234, 7, 1, zlib.crc32(anchors))
    return seal(raw)+seal(head+machine)


class MountTest(unittest.TestCase):
    def test_orientations(self):
        for turn in range(24):
            layout(bays(turn), b"")
            for invalid in (bays(turn, support=EMPTY), bays(turn, span=-360.), bays(turn, lift=1.)):
                with self.assertRaises(ValueError):
                    layout(invalid, b"")

    def test_arrival(self):
        for previous in (MAGIC, b"IGJ\x01", b"IGEN\x02\x01", bytes([1])*16, bytes([2])*16, bytes([3])*16, bytes([4])*16):
            with self.assertRaises(ValueError):
                layout(bays(7), previous)

    def test_crossed_records(self):
        raw = bays(7)
        with self.assertRaises(ValueError):
            layout(raw[:179] + bays(8)[179:], b"")
        for index in (4, 20, 36, 52, 80, 90, 106, 126):
            joint = bytearray(raw[179:-4])
            joint[index] ^= 1
            # Preserve the inner checksum for a changed machine field.
            # Identity mutations get new checksums to exercise the binding.
            if index in (90, 106):
                joint[84:220] = seal(joint[84:216])
            with self.assertRaises(ValueError):
                layout(raw[:179] + seal(joint), b"")
        for length in range(len(raw)):
            with self.assertRaises(ValueError):
                layout(raw[:length], b"")

    def test_changed(self):
        raw = bytearray(bays(7))
        for index in range(len(raw)):
            raw[index] ^= 1
            with self.assertRaises(ValueError):
                layout(bytes(raw), b"")
            raw[index] ^= 1


if __name__ == "__main__":
    unittest.main()
