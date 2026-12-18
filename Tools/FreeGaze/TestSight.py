"""Native sightline verifier and stock-reference rejection."""
import unittest
from TestCrown import route
from SightReport import compare


class SightTest(unittest.TestCase):
    def test_paired(self):
        base=route("trail")
        for enabled in (False,True):
            values=["-GazeReadFir"+(" -GazeSightline" if enabled else ""),
                    "GENESIS_FLEX layer=1 material=MI_FirSightline wpo=1",
                    f"GAZE_SIGHT bound enabled={int(enabled)} wind=island"]
            for n in (0,340,415,484,505,636,682,719,1259):
                values.append(f"GAZE_SIGHT sample={n} amount={int(enabled)} maxError=0.0001")
            values.append(f"GAZE_SIGHT restored active={1261 if enabled else 0} maxError=0.0001")
            text="\n".join(values)+"\n"+base
            self.assertEqual(compare(text,base,"crown",enabled)["first"],0)
            for altered in (text+" GAZE_NEEDLES bound",text+" Failed to compile Material",
                            text.replace("wind=island",""),text.replace("FirSightline","NaniteNeedles"),
                            text.replace("wpo=1","wpo=0"),text.replace("-GazeReadFir","-GazeWriteFir"),
                            text.replace("0.0001","0.30"), text.replace("sample=484","sample=485"),
                            text.replace("STEP 300 10","STEP 300 11"),text.replace("restored","missing")):
                with self.assertRaises(ValueError):
                    compare(altered,base,"crown",enabled)
            with self.assertRaises(ValueError):
                compare(text,base,"crown",not enabled)
