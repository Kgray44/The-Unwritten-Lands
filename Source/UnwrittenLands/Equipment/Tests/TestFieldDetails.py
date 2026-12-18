"""Independent checks of the local binary record reader and review screenshot test."""
import math
from pathlib import Path
import unittest
from unittest.mock import patch

import numpy as np

import CheckFieldJournal as journal
import CheckFieldReview as review


class TestDetails(unittest.TestCase):
    def test_record(self):
        values = [0x46434D31,1,b"n"*32,b"h"*32,1,2,3,4,1,b"w"*16,0,
                  *([0.]*6),36.,50.,4.,2500.,0.,0,math.degrees(2*math.atan(.36)),1014,550,0.,0,1]
        ident = "".join(f"{i:08X}" for i in range(1,5))
        def pack(v):
            return journal.record.pack(*v)+journal.weather.pack(5.,.25,0.,1.)+b"c"*32
        raw = pack(values)
        self.assertEqual(journal.decode(raw,ident)[0],(1014,550))
        for broken in (raw[:-1],raw+b"x",raw[:64],bytes(513)):
            with self.assertRaises(AssertionError):
                journal.decode(broken,ident)
        for i,x in ((1,2),(4,5),(8,0),(10,8),(12,float("nan")),(17,24.),(18,201.),
                    (19,0.),(20,.1),(21,10.),(22,5),(23,30.),(24,0),(26,10.),(28,0)):
            row = values.copy()
            row[i]=x
            with self.assertRaises(AssertionError):
                journal.decode(pack(row),ident)

        manual=values.copy()
        manual[1]=2
        for climate in (0,1):
            manual[-1]=climate
            def encode(hz,iso):
                env=journal.weather.pack(5.,.25,0.,1.) if climate else b""
                return journal.record.pack(*manual)+env+journal.manual.pack(hz,iso)+b"c"*32
            for hz,iso in [(1,50),(4,1600),(8000,12800)]:
                self.assertEqual(journal.decode(encode(hz,iso),ident)[0],(1014,550))
            for broken in [encode(3,100),encode(125,51),encode(0,100),encode(4,1600)[:-1]]:
                with self.assertRaises(AssertionError):
                    journal.decode(broken,ident)
            for index,x in ((1,3),(21,1.)):
                old=manual[index]
                manual[index]=x
                with self.assertRaises(AssertionError):
                    journal.decode(encode(4,1600),ident)
                manual[index]=old
            manual[26:28]=[10.,109]
            with self.assertRaises(AssertionError):
                journal.decode(encode(4,1600),ident)
            manual[26:28]=[0.,0]

    def test_review(self):
        folder = Path.cwd()
        photos = [(folder/f"ScreenShot{i:05d}.png",None,None) for i in range(8)]
        log = ('FIELD_SURVEY PASS\nFIELD_REVIEW verified=640x347\n'
               'Tracing Screenshot "ScreenShot00081" taken with size: 1014 x 550\nFIELD_REVIEW closed')
        sample = np.linspace(0.,1.,720).reshape(240,3)
        with patch.object(review,"evidence",return_value=photos),patch.object(review,"png_size",return_value=(1014,550)), \
             patch.object(Path,"is_symlink",return_value=False),patch.object(Path,"stat") as stat:
            stat.return_value.st_size=1000
            with patch.object(review,"tiles",side_effect=[sample,sample+.001]):
                review.verify(log,folder)
            for changed in (1.-sample,sample+.16):
                with patch.object(review,"tiles",side_effect=[sample,changed]),self.assertRaises(AssertionError):
                    review.verify(log,folder)


if __name__=="__main__":
    unittest.main()
