from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
class PondCrouchSource(unittest.TestCase):
    def test_owner_refuses_before_ground(self):
        owner=(ROOT/'Source/UnwrittenLands/Character/ExplorerPresence.cpp').read_text(encoding='utf-8-sig')
        self.assertIn('!Move->IsMovingOnGround() || !Move->CurrentFloor.IsWalkableFloor()',owner)
    def test_actual_stage8_waits_ordinary_stance_once(self):
        ui=(ROOT/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text(encoding='utf-8-sig')
        stage=ui.split('case 7:{',1)[1].split('case 9:',1)[0]
        prior,later=stage.split('case 8:{',1)
        self.assertNotIn('Tap(EKeys::C)',prior)
        self.assertIn('FloorReady=Dry&&Walking&&Walkable&&Frames',later)
        self.assertIn('if(!PondCrouchRequested){',later)
        self.assertIn('if(!FloorReady)return true;',later)
        self.assertEqual(later.count('Tap(EKeys::C)'),1)
        self.assertIn('Tap(EKeys::C);PondCrouchRequested=true;',later)
        self.assertIn('Walker->bIsCrouched',later)
        self.assertIn('Move->bWantsToCrouch',later)
        self.assertIn('PondActualCrouchAt+.35',later)
        self.assertIn('TextureChecked=FloorReady&&PondCrouchRequested&&Crouched&&Wants&&StanceSettled',later)
        self.assertIn('TextureReady&&IsCaptureReady(TEXT("Low"))',later)
        self.assertIn('STUDIO_HYDRAULIC_POND_GATE',later)
        self.assertIn('if(!CaptureReadyNow)return true;',later)
        self.assertIn('!Site->StudioHydraulicOutletContact(Outlet)',later)
        self.assertNotIn('SetMovementMode',later)
        self.assertNotIn('->Crouch()',later)
        self.assertNotIn('bWantsToCrouch=',later)
if __name__=='__main__': unittest.main()
