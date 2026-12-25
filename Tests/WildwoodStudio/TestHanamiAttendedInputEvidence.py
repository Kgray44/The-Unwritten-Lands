import unittest
from HanamiAttendedInputEvidence import actual_movement
def edge(t,f,kind="pressed",key="W",eligible="1"):
    return dict(time=str(t),frame=str(f),position_cm="0,0,0",physical=key,logical=key,automation="0",forwarded="1",local="1",grounded="1",eligible=eligible,edge=kind)
def row(t,f,x,vel="20,0,0",eligible="1"):
    return dict(time=str(t),frame=str(f),position_cm=f"{x},0,0",velocity_cm_s=vel,automation="0",visiting="1",local="1",pawn="1",grounded="1",ready="1",eligible=eligible,curtain="0",menu="0")
class ActualNativeInputEvidence(unittest.TestCase):
    def test_two_short_native_presses_motion(self):
        e=[edge(1,100),edge(1.01,100,"released"),edge(2,160),edge(2.01,160,"released")]
        r=[row(1.02,101,0),row(2.02,161,51)]
        self.assertEqual(actual_movement(r,e)["actual_max_horizontal_delta_cm"],51)
    def test_no_fallback_for_motion_only_or_repeat(self):
        e=[edge(1,100),edge(1.01,100,"released"),edge(2,160),edge(2.01,160,"released")]
        r=[row(1.02,101,0),row(2.02,161,51)]
        for bad in ([],[e[0],e[2]],e[:2],e[:2]+[edge(2,160,eligible="0"),edge(2.01,160,"released",eligible="0")]):
            with self.assertRaises(ValueError):actual_movement(r,bad)
        with self.assertRaises(ValueError):actual_movement([row(1.02,101,0),row(2.26,180,51)],e)
        with self.assertRaises(ValueError):actual_movement([row(1.02,101,0),row(2.02,161,49.99)],e)
        with self.assertRaises(ValueError):actual_movement([row(1.02,101,0),row(2.02,161,51,vel="10,0,0")],e)
if __name__=="__main__":unittest.main()
