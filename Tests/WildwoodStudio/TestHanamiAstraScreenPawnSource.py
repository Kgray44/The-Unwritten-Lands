"""Source regression for the actual UE5.9 TObjectPtr<APawn> compiler error."""
from pathlib import Path
import unittest
class PawnSource(unittest.TestCase):
    def test_actual_screen_trace_extracts_pawn_pointer(self):
        s=(Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text()
        line=next(l for l in s.splitlines() if 'SCENE_QUERY_STAT(AstraScreenSolid)' in l)
        self.assertIn('if(const auto* Pawn=PC->GetPawn().Get())Params.AddIgnoredActor(Pawn);',line)
        self.assertIn('LineTraceSingleByChannel(WorldHit,Start,End,ECC_Visibility,Params)&&WorldHit.bBlockingHit',line)
        self.assertNotIn('Pawn=PC->GetPawn())',line)
if __name__=='__main__':unittest.main()
