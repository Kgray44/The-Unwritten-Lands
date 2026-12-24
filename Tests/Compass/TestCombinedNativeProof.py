"""Parser fixtures only; never treated as actual motor/wearable evidence."""
import sys
import tempfile
import unittest
from pathlib import Path
from PIL import Image

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/"Tools"))
import CompassQualification as Q
import CompassWearableQualification as W


def row(stage,tick,contact,crank,shaft,amps,torque,energy,brake):
    volts=1.2*shaft+8*amps
    return (f"COMPASS_MOTOR_READING stage={stage} Tick {tick} | {tick/120.:.3f} s | Contact {contact} / Crank {crank:.3f} rad/s | motor {shaft:.3f} rad/s"
            f" / Motor {volts:.3f} V | {amps:.3f} A | {torque:.3f} N m / Hand input {energy:.3f} J | kinetic 0.000 J | heat {energy:.3f} J"
            f" / Winding loss {energy:.3f} J | brake work {brake:.3f} J / Energy residual 0 J")


def motor():
    return "\n".join(("COMPASS_MOTOR_REVIEW PASS actual_focus_steps_reset_discard_restore=1",
        "COMPASS_MOTOR_FONT text=The Field Manual face=IMFellEnglish.ttf width=230.0 glyph_width=200.0",
        "COMPASS_MOTOR_FONT text=Index face=Caveat.ttf width=70.0 glyph_width=55.0",
        row("free_open",0,"open",0,0,0,0,0,0),row("free_spin",360,"open",3,0,0,0,5,0),
        row("free_loaded",720,"closed",3,4,.5,.6,10,0),row("reset",0,"open",0,0,0,0,0,0),
        row("brake_loaded",720,"closed",3,.4,1,1.2,10,1),
        row("reverse_loaded",720,"closed",3,-4,-.5,-.6,10,0)))


class AdditionalProof(unittest.TestCase):
    def test_motor(self):
        actual=motor();self.assertEqual(Q.motor_readings(actual)["stages"]["free_loaded"]["tick"],720)
        for modified in (actual.replace("glyph_width=55.0","glyph_width=0.0"),actual.replace("face=Caveat.ttf","face=Roboto.ttf"),actual.replace("stage=reset Tick 0","stage=reset Tick 1"),actual.replace("stage=brake_loaded","stage=free_loaded"),actual.replace("motor -4.000","motor 4.000"),actual.replace("Energy residual 0 J","Energy residual 1 J")):
            with self.assertRaises(ValueError):Q.motor_readings(modified)

    def test_wearable(self):
        rev="a"*40
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)/"WayfinderTest-Kestrel-Wearable-fixture";root.mkdir()
            log=root/"probe.log"
            original=("GENESIS_BUILD id=123 revision=aaaaaaaa\nLogExit: Exiting.\nKESTREL_NATIVE_PROBE PASS ok\n"
                "KESTREL_WEARABLE_STAGE stage=30 strap_cm=2.0 mount=3.0 speed=121.0 distance=60.0 crouched=0\n"
                "KESTREL_WEARABLE_STAGE stage=31 strap_cm=2.0 mount=3.0 speed=401.0 distance=60.0 crouched=0\n"
                "KESTREL_WEARABLE_STAGE stage=39 strap_cm=2.0 mount=3.0 speed=66.0 distance=60.0 crouched=1\n"
                "KESTREL_WEARABLE PASS ground walk mount motion=3.0 run=3.0 camera_grip_cm=1.0 winch_grip_cm=1.0 strap_walk_cm=2.0 strap_run_cm=2.0 crouch_mount_cm=3.0 crouch_strap_cm=2.0")
            log.write_text(original)
            for i,name in enumerate(W.REQUIRED):Image.new("RGB",(320,240),(i*40,0,0)).save(root/(name+".png"))
            self.assertEqual(W.inspect(log,root,revision=rev,resolution=(320,240),exit_code=0)["status"],"LOCAL_WEARABLE_PASS_PENDING_VISUAL_REVIEW")
            for bad in (original.replace("crouched=1","crouched=0"),original.replace("speed=401.0","speed=30.0"),original.replace("strap_walk_cm=2.0","strap_walk_cm=0.0")):
                log.write_text(bad)
                with self.assertRaises(ValueError):W.inspect(log,root,revision=rev,resolution=(320,240),exit_code=0)
            log.write_text(original);(root/(W.REQUIRED[-1]+".png")).write_bytes((root/(W.REQUIRED[0]+".png")).read_bytes())
            with self.assertRaises(ValueError):W.inspect(log,root,revision=rev,resolution=(320,240),exit_code=0)


if __name__=="__main__":unittest.main()
