"""Synthetic motion receipts to test the validator. No gameplay evidence."""
import unittest

from CheckFieldMotion import player_views


class Motion(unittest.TestCase):
    def setUp(self):
        phases = [0]*3+[1]*8+[2]*10+[3]*6+[4]*16+[7]*6+[2]*5+[8]*8+[0]*10
        self.files = [(f"ScreenShot{i:05d}","1014","550") for i in range(144)]
        rows = []
        for i,phase in enumerate(phases*2):
            name = self.files[i][0]
            rows.extend((f"FIELD_FRAME i={i} t=0",f"FIELD_VIEWPORT i={i} leaf={name} phase={phase} "
                         f"visible={int(phase!=0)} wristCm={.03 if phase else -1.} "
                         f"supportCm={.01 if phase else -1.} buttonCm={1.21 if phase else -1.} "
                         f"at={i},0,0 first={i//72} fov={39.598 if phase==4 else 90.}",
                         f'Tracing Screenshot "{name}" taken with size: 1014 x 550'))
        self.log = "\n".join(rows)+"\nFIELD_MOTION PASS"

    def test_qualified(self):
        rendered,wrist,peak=player_views(self.log,self.files)
        self.assertEqual((wrist,peak[0]),(.03,1.))
        self.assertEqual(rendered[101],["ScreenShot00101",1,4,39.598])
        easing = self.log.replace("fov=39.598","fov=88.473",1)
        self.assertEqual(player_views(easing,self.files)[0][27][3],88.473)

    def test_wrong_frame(self):
        for a,b in (("leaf=ScreenShot00002","leaf=ScreenShot00003"),("FIELD_VIEWPORT i=5 ","FIELD_VIEWPORT i=6 "),
                    ("FIELD_VIEWPORT i=7 ",""),("phase=8 visible=1","phase=8 visible=0"),
                    ("wristCm=0.03","wristCm=2.4"),("wristCm=0.03","wristCm=nan"),
                    ("wristCm=-1.0","wristCm=0.0")):
            with self.subTest(a=a),self.assertRaises(AssertionError):
                player_views(self.log.replace(a,b,1),self.files)
        with self.assertRaises(AssertionError):
            player_views(self.log.replace("phase=1 ","phase=2 "),self.files)
        for a,b in (("supportCm=0.01","supportCm=5"),("buttonCm=1.21","buttonCm=4"),("fov=39.598","fov=90"),
                    ("first=1","first=0")):
            with self.subTest(a=a),self.assertRaises(AssertionError):
                player_views(self.log.replace(a,b),self.files)
        rows=self.log.splitlines()
        rows[7],rows[8]=rows[8],rows[7]
        with self.assertRaises(AssertionError):
            player_views("\n".join(rows),self.files)
