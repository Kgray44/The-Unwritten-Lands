"""Memory-only fixtures. No photo, user slot or journal file is read."""
import struct
import unittest

from CheckMarks import PIECE
from TestMarks import cabin, footer
from VerifyGallery import inspect, privacy

LEAF = "ScreenShot00012.png"
LABEL = LEAF + "." + (b"h"*32).hex() + ".lens"
WORLD = bytes([100])*16


def mark():
    raw = cabin()
    for i, row in enumerate(PIECE.iter_unpack(bytes(raw[21:]))):
        if i in (6, 7):
            table = i == 6
            PIECE.pack_into(raw, 21+i*PIECE.size, *row[:3], 595., -37., 2100. if table else 2172.,
                            4 if table else 25, 0 if table else 12, 0, 0, 0)
    body, crc = footer(raw)
    return b"GVAS"+WORLD+body, int(crc, 16)


def lens(world=WORLD, weather=0):
    return struct.pack("<II32s32s4Iq16sB6d5difii diB", 0x46434D31, 1, b"n"*32, b"h"*32,
                       11, 12, 13, 14, 1, world, 0, *([0.]*6), 36., 50., 4., 1000., 0., 0,
                       39.59775, 1280, 800, 0., 0, weather) + bytes(weather*28+32)


class GalleryTest(unittest.TestCase):
    def test_frame_and_receipt(self):
        raw, crc = mark()
        inspect(raw, crc)
        for weather in (0, 1):
            self.assertEqual(privacy(raw, lens(weather=weather), LEAF, LABEL), (1280, 800))
        for bad in (lens(bytes([8])*16), lens()[:-1], lens()+b"x", lens(weather=2)):
            with self.assertRaises(ValueError):
                privacy(raw, bad, LEAF, LABEL)
        for bad in ("../"+LEAF, "camp.png", LEAF+".png"):
            with self.assertRaises(ValueError):
                privacy(raw, lens(), bad, LABEL)
        with self.assertRaises(ValueError):
            privacy(raw, lens(), LEAF, LABEL.replace("68", "69"))

    def test_private_fields(self):
        raw, crc = mark()
        for text in (LEAF, ".LENS", "PhotoId", "PHOTOGRAPHS-v1"):
            for encoding in ("ascii", "utf-16-le"):
                with self.assertRaises(ValueError):
                    inspect(raw+text.encode(encoding), crc)
        for part in (lens()[8:40], lens()[40:72], lens()[72:88]):
            for value in (part, part.hex().encode(), part.hex().upper().encode("utf-16-le")):
                with self.assertRaises(ValueError):
                    privacy(raw+value, lens(), LEAF, LABEL)
        with self.assertRaises(ValueError):
            privacy(raw+"0000000B0000000C0000000D0000000E".encode(), lens(), LEAF, LABEL)

    def test_damaged_and_swapped(self):
        raw, crc = mark()
        with self.assertRaises(ValueError):
            inspect(raw, crc+1)
        for index in range(641):
            changed = bytearray(raw)
            changed[20+index] ^= 1
            with self.assertRaises(ValueError):
                inspect(bytes(changed), crc)
        for offset in (32, 72, 73, 75):
            changed = bytearray(raw[20:-4])
            changed[21+7*77+offset] ^= 1
            body, revised = footer(changed)
            with self.assertRaises(ValueError):
                inspect(raw[:20]+body, int(revised, 16))


if __name__ == "__main__":
    unittest.main()
