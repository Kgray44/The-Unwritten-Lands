"""Synthetic motion receipts to test the validator. No gameplay evidence."""
import unittest

import math
from CheckFieldMotion import PARENT, check_turns, joint_motion, player_views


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

    def with_joints(self,change):
        lines = []
        for line in self.log.splitlines():
            lines.append(line)
            if line.startswith("FIELD_VIEWPORT"):
                index,leaf = line.split()[1:3]
                i = int(index.split("=")[1])
                values = {name:(0,0,0,1) for name in PARENT}
                change(i,values)
                pairs = " ".join(name+"="+",".join(map(str,q)) for name,q in values.items())
                lines.append(f"FIELD_JOINTS {index} {leaf} {pairs}")
        return "\n".join(lines)

    def test_wrap_and_sign(self):
        def change(i,values):
            angle = math.radians(179 if i%2 else -179)/2
            sign = 1 if i%3 else -1
            for name in values:
                values[name] = (0,0,sign*math.sin(angle),sign*math.cos(angle))
        log = self.with_joints(change)
        rendered = player_views(log,self.files)[0]
        peaks = joint_motion(log,rendered)
        self.assertEqual(len(peaks),14)
        check_turns(peaks,rendered)
        for angle,i,name in peaks:
            self.assertAlmostEqual(angle,2.)
            self.assertTrue(name.startswith("palm_"))

    def test_flip_with_perfect_contact(self):
        for at,bone,reported in ((4,"lowerarm_l","hand_l"),(21,"thumb_03_r","thumb_03_r"),
                                 (97,"index_03_r","index_03_r"),(135,"index_03_l","index_03_l")):
            def change(i,values):
                if i==at:
                    values[bone] = (1,0,0,0)
            log = self.with_joints(change)
            rendered = player_views(log,self.files)[0]
            peaks = joint_motion(log,rendered)
            self.assertEqual(peaks[0][0],180.)
            with self.assertRaisesRegex(AssertionError,reported+".*"+self.files[at][0]):
                check_turns(peaks,rendered)

    def test_component_motion_masks_local_wrist_flip(self):
        # Both move by 60 degrees in opposite directions. Only the wrist
        # relative to the forearm exceeds 90 degrees.
        def change(i,values):
            if i==35:
                for key in values:
                    if key.endswith("_r"):
                        values[key] = (-.5 if key=="lowerarm_r" else .5,0,0,math.sqrt(.75))
        log = self.with_joints(change)
        rendered = player_views(log,self.files)[0]
        peaks = joint_motion(log,rendered)
        self.assertAlmostEqual(peaks[0][0],120.)
        self.assertEqual(peaks[0][2],"hand_r")
        with self.assertRaisesRegex(AssertionError,"hand_r"):
            check_turns(peaks,rendered)

    def test_invalid_rotation_receipts(self):
        log = self.with_joints(lambda i,values:None)
        rendered = player_views(log,self.files)[0]
        prefix = "FIELD_JOINTS i=0 leaf=ScreenShot00000"
        for a,b in ((prefix,""),(prefix,prefix+"\n"+prefix),(prefix,prefix+"1"),
                    (prefix,prefix.replace("i=0","i=1")),("hand_r=","hand_l="),
                    ("hand_l=0,0,0,1",""),("0,0,0,1","0,0,nan,1"),("0,0,0,1","0,0,0,0")):
            with self.subTest(b=b),self.assertRaises(AssertionError):
                joint_motion(log.replace(a,b,1),rendered)
        lines = log.splitlines()
        lines[2],lines[3] = lines[3],lines[2]
        with self.assertRaises(AssertionError):
            joint_motion("\n".join(lines),rendered)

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
