"""Memory-only fixtures for the independent private mark inspector."""

import struct
import unittest
import zlib

from CheckMarks import check_cabin


def footer(body):
    digest = zlib.crc32(body)
    return bytes(body) + struct.pack("<I", digest), f"{digest:08x}"


def cabin():
    raw = bytearray(b"HM\x01\x01" + bytes([100])*16 + b"\x08")
    for number, (kind, x, y, z, socket, active, support) in enumerate((
            (6, 0, 0, 0, 0, 0, 0), (8, 171, 0, 0, 0, 0, 1), (9, 0, 171, 0, 1, 0, 1),
            (8, 0, -171, 0, 3, 0, 1), (10, 0, 0, 260, 0, 0, 1), (7, -171, 0, 0, 2, 1, 1),
            (4, 87, 75, 0, 0, 0, 1), (0, 87, 75, 72, 0, 1, 7)), 1):
        raw.extend(struct.pack("<16s4I16s3d5B", bytes([number])*16, 1, 0, 0, 1, bytes([support])*16,
                               x+500, y-37, z+2100, kind, socket*6, socket, active, 0))
    return raw


class PrivateMarkTest(unittest.TestCase):
    def test_stale_footer(self):
        raw = cabin()
        valid, digest = footer(raw)
        self.assertEqual(check_cabin(valid, digest), bytes([100])*16)
        raw[4] ^= 1
        changed, other = footer(raw)
        self.assertEqual(zlib.crc32(changed), zlib.crc32(valid))  # identical residue
        self.assertNotEqual(other, digest)
        with self.assertRaisesRegex(ValueError, "checksums"):
            check_cabin(raw + valid[-4:], digest)
        with self.assertRaisesRegex(ValueError, "checksums"):
            check_cabin(changed, digest)

    def test_bad_lengths(self):
        data, digest = footer(cabin())
        for length in range(len(data)):
            with self.assertRaises(ValueError):
                check_cabin(data[:length], digest)
        with self.assertRaises(ValueError):
            check_cabin(data + bytes(1), digest)

    def test_valid_checksum_wrong_content(self):
        for offset, reason in ((21+77, "duplicate"), (21+7*77+32, "support"),
                               (21+7*77+75, "state"), (21+2*77+74, "orientation")):
            raw = cabin()
            raw[offset:offset+1] = b"\0"
            if reason == "duplicate":
                raw[offset:offset+16] = raw[21:37]
            with self.assertRaisesRegex(ValueError, reason):
                check_cabin(*footer(raw))


if __name__ == "__main__":
    unittest.main()
