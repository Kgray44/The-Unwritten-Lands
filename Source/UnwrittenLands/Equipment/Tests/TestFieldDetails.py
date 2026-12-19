"""Independent checks of the local binary record reader and review screenshot test."""
import math
from pathlib import Path
import unittest
from unittest.mock import patch

import numpy as np

import CheckFieldJournal as journal
import CheckFieldReview as review


class TestDetails(unittest.TestCase):
    def test_wildlife_and_large_coordinates(self):
        ident="00000001000000020000000300000004"
        world=b"w"*16
        def make(member=0,kind=8,habitat=1,marker=0x31534346):
            return journal.sighting.pack(marker,habitat,member,kind)
        for x,y in ((-102400.,102400.),(102400.,-102400.),(-6400.01,6399.99),(6400.01,-6399.99)):
            origin=(5823000000.25,-6800000123.5)
            position=(origin[0]+x,origin[1]+y,594.125)
            def record(tail=b"",scope=world,seconds=0.,samples=0):
                block=journal.record.pack(0x46434D31,1,b"n"*32,b"h"*32,1,2,3,4,1,scope,0,
                    *position,0.,0.,0.,36.,50.,4.,2500.,0.,0,math.degrees(2*math.atan(.36)),
                    1014,550,seconds,samples,0)
                return block+tail+b"c"*32
            legacy=record()
            for member in (0,0xffffffff):
                tagged=record(make(member))
                self.assertEqual(len(tagged),len(legacy)+13)
                self.assertLessEqual(len(tagged),512)
                self.assertEqual(journal.decode(legacy,ident),journal.decode(tagged,ident))
                fields=journal.record.unpack_from(tagged)
                self.assertEqual(fields[11:14],position)
                for i,offset in enumerate((x,y)):
                    self.assertAlmostEqual((fields[11+i]-origin[i])*.01,offset*.01,places=7)
            for wrong in (make(kind=255),make(habitat=0),make(marker=0),make()[:-1],make()*2):
                with self.assertRaises(AssertionError):
                    journal.decode(record(wrong),ident)
            for invalid in (record(make(),bytes(16)),record(make(),world,2.,3)):
                with self.assertRaises(AssertionError):
                    journal.decode(invalid,ident)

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

        for shape,(w,h) in enumerate(((825,550),(732,549),(550,550),(976,549)),1):
            frame=values.copy()
            frame[1]=3
            frame[23:26]=[math.degrees(2*math.atan(.36*w/1014)),w,h]
            def formatted(dials=0,code=shape,width=1014):
                suffix=journal.format_info.pack(code,width,550,dials)
                return pack(frame)[:-32]+suffix+(journal.manual.pack(125,100) if dials else b"")+b"c"*32
            for manual_mode in (0,1):
                self.assertEqual(journal.decode(formatted(manual_mode),ident)[0],(w,h))
            for bad in (formatted(code=0),formatted(code=5),formatted(width=1000),formatted(2),formatted()[:-1]):
                with self.assertRaises(AssertionError):
                    journal.decode(bad,ident)
            frame[23]=values[23]
            with self.assertRaises(AssertionError):
                journal.decode(formatted(),ident)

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
            manual[21]=1.
            self.assertEqual(journal.decode(encode(4,1600),ident)[1][4],1.)
            for index,x in ((1,3),(21,5.01)):
                old=manual[index]
                manual[index]=x
                with self.assertRaises(AssertionError):
                    journal.decode(encode(4,1600),ident)
                manual[index]=old
            manual[26:28]=[10.,109]
            with self.assertRaises(AssertionError):
                journal.decode(encode(4,1600),ident)
            manual[26:28]=[0.,0]

    def test_manual_plates(self):
        import CheckFieldCalibration as run
        labels=("base","iso","faster","iris","slower","bias")
        readings=((4,4,1600,0),(4,4,3200,0),(4,8,3200,0),
                  (5.65685,8,3200,0),(5.65685,4,3200,0),(4,4,1600,1))
        receipts=""
        for name,(iris,hz,iso,bias) in zip(labels,readings):
            data=f"iris={iris:.5f} hz={hz} iso={iso} bias={bias:.2f}"
            receipts+=(f"FIELD_EXPOSE {name}\nFIELD_FINAL_LIGHT applied=1 {data}0\n"
                       f"FIELD_MANUAL_LIGHT {data}\nFIELD_LENS mm=50.0\n"
                       "GENESIS_PHOTO position=trees fov=39.60\nFIELD_PRINT ok=1\n")
        receipts+=("FIELD_EXPOSE auto_bias\nFIELD_AUTO_LIGHT restored=1 bias=1.5\n"
                   "FIELD_LENS mm=50.0 bias=1.00 kelvin=0\nFIELD_PRINT ok=1\n"
                   "FIELD_EXPOSE automatic\nFIELD_AUTO_LIGHT restored=1 bias=0.5\n"
                   "FIELD_LENS mm=50.0 bias=0.00 kelvin=0\nFIELD_PRINT ok=1\nFIELD_RESTORED exposure\n"
                   "FIELD_EXPOSE quick\nGENESIS_PHOTO position=trees fov=90.00\nFIELD_EXPOSURE PASS\nFIELD_WALK PASS\n")
        self.assertEqual(len(run.control_blocks(receipts)),9)
        run.compare((.3,.5,.3,.1,.3,.5))
        for old,new in [("restored=1","restored=0"),("hz=4","hz=8"),("applied=1","applied=0"),
                        ("iso=3200","iso=1600"),("bias=1.00","bias=2.00"),("trees","shore"),
                        ("90.00","39.60"),("WALK PASS","WALK FAIL"),("bias=1.5","bias=1.0"),
                        ("auto_bias","automatic"),("FIELD_AUTO_LIGHT ","FIELD_AUTO_LIGHT FIELD_AUTO_LIGHT "),
                        ("FIELD_FINAL_LIGHT ","FIELD_FINAL_LIGHT FIELD_FINAL_LIGHT ")]:
            self.assertIn(old,receipts)
            with self.assertRaises(AssertionError):
                run.control_blocks(receipts.replace(old,new,1))
        for levels in [(.3,.3,.3,.1,.3,.5),(.3,.5,.45,.1,.3,.5),(.3,.5,.3,.1,.3,.8)]:
            with self.assertRaises(AssertionError):
                run.compare(levels)

    def test_review_switches(self):
        for detail in (0,1):
            session=("640x347\nFIELD_AID prepared=888320 id=7\n"
                     "FIELD_AID selected=1 detail=0 id=7\n"
                     f"FIELD_AID selected=0 detail={detail} id=7\n")
            self.assertEqual(len(review.switches(session,detail)),3)
            for old,new in [("888320","888321"),("id=7","id=8"),("selected=0","selected=1"),
                            ("selected=1","FIELD_REVIEW closed\nselected=1")]:
                with self.assertRaises(AssertionError):
                    review.switches(session.replace(old,new,1),detail)
            with self.assertRaises(AssertionError):
                review.switches(session,not detail)

    def test_single_review_source(self):
        folder=Path.cwd()
        photo=folder/"ScreenShot00010.png"
        shot=lambda i:f'Tracing Screenshot "ScreenShot{i:05d}" taken with size: 1014 x 550\n'
        log=("-FieldMarks\nFIELD_REVIEW verified=640x347\nFIELD_AID prepared=888320 id=8\n"
             "FIELD_MARKS edges=1 highlights=0\n"+shot(11)+"FIELD_AID selected=1 detail=0 id=8\n"+
             shot(12)+"FIELD_AID selected=0 detail=0 id=8\n"+shot(13)+"FIELD_REVIEW closed\n")
        base=np.linspace(0.,1.,720).reshape(240,3)
        with patch.object(Path,"is_symlink",return_value=False),patch.object(Path,"stat") as stat, \
             patch.object(review,"png_size",return_value=(1014,550)),patch.object(review,"tiles",return_value=base), \
             patch.object(review.Image,"open") as opened,patch.object(review,"verify_marks") as verify:
            stat.return_value.st_size=100
            opened.return_value.__enter__.return_value.convert.return_value=np.zeros((550,1014,3),dtype=np.uint8)
            review.verify_preview(log,folder,[photo],photo)
            self.assertEqual(verify.call_args.args[-1].splitlines()[0],"640x347")
            self.assertEqual([c.args[0].name for c in opened.call_args_list],
                             [f"ScreenShot{i:05d}.png" for i in (11,12,13)])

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
