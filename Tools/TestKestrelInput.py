"""Source invariant paired with the actual packaged viewport-driven Kestrel probe."""
from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
def source(name):
    return (ROOT/"Source/UnwrittenLands"/name).read_text(encoding="utf-8")
class KestrelPlayerInput(unittest.TestCase):
    def test_deploy_is_a_real_remappable_nonfullscreen_action(self):
        key=source("Keybinds.cpp")
        self.assertIn('{EKeys::F4,TEXT("Deploy / fold glider")',key)
        self.assertIn('Params.Key==BoundKey(EKeys::F4)',key)
        self.assertNotIn('Params.Key==EKeys::F11',key)
        self.assertIn('Key==EKeys::F4',key)
    def test_prompts_use_binding_not_fullscreen_key(self):
        for name in ("FieldGuide.cpp","Kestrel/KestrelPractice.cpp","UI/WayfinderActions.cpp"):
            text=source(name)
            self.assertNotIn("F11",text,name)
            self.assertIn("EKeys::F4",text,name)
        self.assertIn("KeyLabel(EKeys::F4)",source("UI/WayfinderActions.cpp"))
        self.assertNotIn("F11",source("UI/WayfinderDeveloper.cpp"))
    def test_native_probe_exercises_viewport(self):
        probe=source("Kestrel/KestrelPackageProbe.cpp")
        self.assertIn("ViewportClient->InputKey(",probe)
        self.assertIn("BoundKey(EKeys::F4)",probe)
        self.assertNotIn("->ToggleWing()",probe)
        self.assertIn("PressThroughViewport(EKeys::LeftMouseButton)",probe)
        self.assertIn("GroundArmed",probe)
        self.assertIn("ToggleWingFromPointer()",source("Keybinds.cpp"))
        self.assertIn("ApplicationCore", source("UnwrittenLands.Build.cs"))
        practice=source("Kestrel/KestrelPractice.cpp")
        self.assertIn("CameraPhase()!=0",practice)
        self.assertIn("PC->GrappleInHand()",practice)
if __name__=="__main__": unittest.main()
