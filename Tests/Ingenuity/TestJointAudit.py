"""Minimal synthetic byte strings exercise the independent verifier, never a real save."""
import math
import struct
import unittest
import zlib
import JointAudit as J


def seal(body):
    return body + struct.pack("<I", zlib.crc32(body))


def guid(i):
    return struct.pack("<4I", i, 0, 0, 1)


WORLD, DEVICE, LEFT, RIGHT = [guid(i) for i in range(101, 105)]
LOG = ("INGENUITY_JOINT assembled=4 stale_rejected=1 foreign_rejected=1\n"
       "INGENUITY_JOINT resumed=1 bytes=224 stale_rejected=1 high_L=870.000000 "
       "lift_m=0.30000000 rad_s=8.00000000 residual_J=0.000000000000\n")


def homes():
    records = b""
    anchors = b""
    for entity, y in [(LEFT, 0.), (RIGHT, 360.)]:
        records += J.PIECE.pack(entity, J.HOST, J.EMPTY, 0., y, 0., 6, 0, 0, 0, 0)
        anchors += struct.pack("<16s16s3d3B", J.HOST, J.EMPTY, 0., y, 0., 0, 6, 0)
    return seal(J.HOME + WORLD + bytes([2]) + records), zlib.crc32(anchors)


def make(half=RIGHT, shift=0., moved=.03, omega=8., loss=0., version=3, delta=0):
    home, layout = homes()
    heat = 9806.65 * moved * (2.3 - moved) - .5 * (3 + 35 / 900) * omega ** 2 - 35 * 9.80665 * .30
    body = seal(b"IGEN\x02\x01" + WORLD + DEVICE + bytes((4, 4, 3, 0, 0, 0)) +
                struct.pack("<11d", .9 - moved, .1 + moved + shift, 0., omega, 9., .3, heat + loss,
                            0., 0., 0., 0.))
    joint = seal(J.JOINT + WORLD + DEVICE + LEFT + half +
                 struct.pack("<4I", 1, version, 2, layout ^ delta) + body)
    return b"GVAS" + home + joint


class TestJointAudit(unittest.TestCase):
    def test_interrupted(self):
        self.assertIn("lift_m=0.30000000", J.verify(make(), LOG))

    def test_bad_records(self):
        for data in (make(LEFT), make(guid(105)), make(shift=.1), make(omega=0.),
                     make(omega=math.nan), make(loss=10.), make(version=0), make(delta=42),
                     make()[:-1], make() + make(), make()[4:]):
            with self.assertRaises(ValueError):
                J.verify(data, LOG)
        for offset in (29, -1, -200):
            data = bytearray(make())
            data[offset] ^= 1
            with self.assertRaises(ValueError):
                J.verify(data, LOG)

    def test_mismatched_log(self):
        for text in ("", LOG.replace("stale_rejected=1", "stale_rejected=0"),
                     LOG.replace("870.", "871."), LOG.replace("0.30000000", "0.40000000")):
            with self.assertRaises(ValueError):
                J.verify(make(), text)


if __name__ == "__main__":
    unittest.main()
