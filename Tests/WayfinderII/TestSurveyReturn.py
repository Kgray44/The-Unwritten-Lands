"""Format and route tests. Binary data here is synthetic, never an Unreal save."""
import math
import struct
import unittest
import zlib
from SurveyReturn import decode, FORMAT
from SurveyWalk import route


def encode(**overrides):
    fields=dict(magic=0x01564c55,seed=232,version=0x53540201,revision=1,layout=1,
                terrain=0x99a651677a7bd471,home=0x9fd5b4e0eb90aebe,upper=0x38ba531f3b93862a,
                plants=0x9617f614646128e7,low=0x45a7414d72532ed7,tree=997791553002,
                model=0x1cdf20f50ba1cf44,art=8401,site=2,x=-27441.2,y=-8951.4,z=5023.04,pitch=7.,yaw=-90.)
    fields.update(overrides)
    payload=struct.pack(FORMAT[:-1],*fields.values(),31926.966,25844.316,2429.67,1.,-88.,
                        -21334.639,-7559.837,3751.46,-6.,-159.7971)
    return payload+struct.pack('<I',zlib.crc32(payload))


class View(unittest.TestCase):
    def test_round_trip(self):
        for value in (0,232,204,17437,4294967295):
            record=decode(encode(seed=value))
            self.assertEqual((value,997791553002,-90.),(record[0],record[6],record[-1][4]))

    def test_shore_version(self):
        new=encode(art=8401 | (3<<16))
        self.assertEqual(decode(new,True),decode(encode()))
        for bits in range(8):
            if bits!=3:
                with self.assertRaises(AssertionError):
                    decode(encode(art=8401 | (bits<<16)),True)
            if bits:
                with self.assertRaises(AssertionError):
                    decode(encode(art=8401 | (bits<<16)))

    def test_bedding_requires_flared_edition(self):
        for bits in range(16):
            record=encode(art=8401 | (bits<<16))
            if bits==15:
                self.assertEqual(decode(record,True,True,bedding=True),decode(encode()))
                with self.assertRaises(AssertionError):
                    decode(record,True,True)
            else:
                with self.assertRaises(AssertionError):
                    decode(record,True,True,bedding=True)

    def test_plunge_edition(self):
        old=encode(art=8401 | (7<<16))
        new=encode(art=8401 | (7<<16) | (1<<20))
        self.assertEqual(decode(new,True,True,plunge=True),decode(old,True,True))
        with self.assertRaises(AssertionError):
            decode(old,True,True,plunge=True)
        with self.assertRaises(AssertionError):
            decode(new,True,True)

    def test_water_review_preserves_actions(self):
        original=route([232,204,17437],True,True,True,True,True).split(',')
        trial=route([232,204,17437],True,True,True,True,True,True).split(',')
        self.assertEqual([r for r in trial if r in original],original)
        extra=[r for r in trial if r not in original]
        self.assertEqual(len(extra),15)
        self.assertTrue(all(r.endswith(' Frame') for r in extra))

    def test_rockfall_edition(self):
        new=encode(art=8401 | (7<<16))
        self.assertEqual(decode(new,True,True),decode(encode()))
        for bits in range(7):
            with self.assertRaises(AssertionError):
                decode(encode(art=8401 | (bits<<16)),True,True)
        with self.assertRaises(AssertionError):
            decode(encode(art=8401 | (4<<16)),False,True)

    def test_erosion(self):
        view=encode(version=0x504c4331)
        self.assertEqual(decode(view,pluck=True),decode(encode()))
        with self.assertRaises(AssertionError):
            decode(view)
        with self.assertRaises(AssertionError):
            decode(encode(),pluck=True)

    def test_each_byte(self):
        data=encode()
        for n,v in enumerate(data):
            with self.assertRaises(AssertionError):
                decode(data[:n]+bytes([v^1])+data[n+1:])
        for short in (data[:-1],data+b'0',b''):
            with self.assertRaises(AssertionError):
                decode(short)

    def test_bad_fields(self):
        for k,v in [('version',1),('magic',0),('layout',0),('upper',0),('art',6901),('tree',0),
                    ('site',3),('x',math.nan),('y',math.inf),('z',100001.),('pitch',-73.),('yaw',181.)]:
            with self.assertRaises(AssertionError):
                decode(encode(**{k:v}))

    def test_only_on_request(self):
        for mark in (True,False):
            commands=route([232,204,17437],True,True,True,mark)
            self.assertEqual(commands.count('HoldK'),3*mark)
            self.assertEqual(commands.count('HoldO'),12)
            self.assertEqual(commands.count('HoldT'),6)
            for part in commands.split('HoldF')[1::2]:
                a,tree,b=part.split('HoldT')
                self.assertEqual('HoldK' in tree,mark)
                self.assertNotIn('HoldK',a+b)


if __name__=='__main__':
    unittest.main()
