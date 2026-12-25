from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
class NativeInput(unittest.TestCase):
    def test_real_forwarded_edge_observation(self):
        s=(ROOT/"Source/UnwrittenLands/Keybinds.cpp").read_text()
        body=s.split("bool AHorizonController::InputKey(const FInputKeyEventArgs& Params)",1)[1].split("#if WITH_DEV_AUTOMATION_TESTS",1)[0]
        self.assertIn("StudioEntryBlocked()",body)
        self.assertIn("const bool Handled=Super::InputKey(Routed);",body)
        self.assertIn("STUDIO_HANAMI_ATTENDED_KEY_EDGE",body)
        self.assertIn("Routed.Event==IE_Pressed||Routed.Event==IE_Released",body)
        self.assertIn("HanamiAttendedPreviewEnabled(GetWorld())",body)
        self.assertIn("!IsMoveInputIgnored()&&!IsPaused()",body)
        self.assertIn("FieldHUD->IsFieldMenuOpen()",body)
        self.assertIn("Pawn->GetCharacterMovement()->IsMovingOnGround()",body)
        self.assertIn("return Handled;",body)
        self.assertEqual(body.count("Super::InputKey("),1)
        self.assertEqual(body.count("return ForwardNative("),3)
        self.assertNotIn("AddMovementInput(",body)
        self.assertNotIn("InputKey(Params);",body)
    def test_record_motion_transition_not_artificial_key_hold(self):
        s=(ROOT/"Source/UnwrittenLands/UI/WayfinderHUD.cpp").read_text()
        body=s.split("void AWayfinderHUD::DrawHUD()",1)[1].split("if(DrawStudioArrivalCurtain())",1)[0]
        self.assertIn("HanamiAttendedControlMoving!=Moving",body)
        self.assertIn("Vel.Size2D()>10.",body)
        self.assertIn("IsInputKeyDown(EKeys::W)",body)
        self.assertIn("automation=0",body)
        self.assertNotIn("AddMovementInput",body)
if __name__=="__main__":unittest.main()
