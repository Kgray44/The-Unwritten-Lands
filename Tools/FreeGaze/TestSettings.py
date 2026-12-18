"""Synthetic rejection cases. Real coverage needs two leased UnrealEditor -game runs."""
import unittest
from pathlib import Path
from SettingsReport import verify_leg, verify_pair, SEED, APPLIED, RESET


class Preferences(unittest.TestCase):
    profile = Path("WayfinderTest-Review").absolute()

    def example(self, restart=False):
        sequence = [0,9,10,10,11,12] if restart else [*range(7),13,7,8,8]
        lines = ["Log file open, 12/17/26 10:00:00",
                 "Session CrashGUID >   UECC-Windows-"+"0"*32,
                 "LogInit: ExecutableName: UnrealEditor.exe",
                 f'LogInit: Command Line: -UserDir="{self.profile}" -SaveToUserDir -WaymarkTest -game '
                 '-WayfinderReview -unattended -GazePreferences -FreeGaze -RenderOffscreen'+
                 (" -GazeRestart" if restart else ""),
                 "LogLoad: Game class is 'HorizonMode'"]
        for i in sequence:
            m = int(i<=6 or i in (11,13))
            lines.append(f"WAYFINDER step={i} page={m-1} focus={m-1} keyboard={m} cursor={m} pause={int(i==11)}")
            if i==2:
                lines.append("GAZE_SETTINGS cancel PASS")
            if i==13:
                lines.append("GAZE_SETTINGS apply PASS")
            if i==11:
                lines.insert(-1,"GAZE_SETTINGS restart PASS eye=65")
        lines += ["GAZE_SETTINGS PASS "+("reset eye=90" if restart else "saved eye=65"),
                  "LogExit: Exiting.","Log file closed, 12/17/26 10:01:00"]
        return "\n".join(lines)

    def test_valid_steps_and_eye(self):
        self.assertEqual([len(s.split()) for s in (SEED,APPLIED,RESET)],[20,37,37])
        for restart in (False,True):
            verify_leg(self.example(restart),self.profile,restart)

    def test_separate_sessions(self):
        before = verify_leg(self.example(),self.profile,False)
        when = self.example(True).replace("10:","11:")
        distinct = when.replace("0"*32,"1"*32)
        verify_pair(before,verify_leg(distinct,self.profile,True))
        with self.assertRaises(ValueError):
            verify_pair(before,verify_leg(when,self.profile,True))
        with self.assertRaises(ValueError):
            verify_pair(before,verify_leg(distinct.replace("11:","10:"),self.profile,True))

    def test_reject_mismatch(self):
        for restart in (False,True):
            good = self.example(restart)
            for broken in (good.replace("keyboard=1","keyboard=0",1),
                           good.replace("WayfinderTest-Review","WayfinderTest-Another"),
                           good.replace("eye=65","eye=66"),
                           good.replace("step=0","step=1"),
                           good+"WAYFINDER FAIL", good+good,
                           good.replace("LogExit: Exiting.",""),good.replace("Log file closed","invalid")):
                with self.assertRaises(ValueError):
                    verify_leg(broken,self.profile,restart)
            with self.assertRaises(ValueError):
                verify_leg(good,self.profile,not restart)


if __name__=="__main__":
    unittest.main()
