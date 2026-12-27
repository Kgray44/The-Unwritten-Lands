"""Source regression: actual startup gate is one-time; subsequent site gates intact."""
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
class ColdLatch(unittest.TestCase):
    def test_actual_initial_curtain_and_arrival_required_before_latch(self):
        s=(ROOT/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text()
        a=s.index('static bool ColdStartWitnessSatisfied=false;')
        b=s.index('HanamiPreview02StartGrouped(GFrameCounter)',a)
        block=s[a:b]
        self.assertEqual(block.count('StudioArrivalResident('),1)
        self.assertLess(block.index('if(!ColdStartWitnessSatisfied)'),block.index('if(StudioCurtainActive||!Site->StudioArrivalResident(ColdNear,ColdCanopy))'))
        self.assertLess(block.index('Fail(TEXT("actual grouped cold-start curtain did not settle"))'),block.index('ColdStartWitnessSatisfied=true;'))
        self.assertIn('STUDIO_HANAMI_COLD_START_WITNESS_SATISFIED',block)
        self.assertIn('static double ColdStartDeadline=Now+180.;',block)
        self.assertEqual(s.count('ColdStartWitnessSatisfied=true;'),1)
        self.assertIn('if(!Site->StudioCoverageResident(FVector2D(ActualLocal.X,ActualLocal.Y),Near,Canopy))return true;',s)
        self.assertIn('StudioHanamiPreview02ColdStartWitness',s[a-600:a])
    def test_latch_truth_table_and_timeout(self):
        def tick(satisfied,curtain,resident,before_deadline):
            if not satisfied:
                if curtain or not resident:return (False,'wait' if before_deadline else 'fail')
                satisfied=True
            return satisfied,'group'
        for curtain,resident in ((True,True),(False,False),(True,False)):
            self.assertEqual(tick(False,curtain,resident,True),(False,'wait'))
            self.assertEqual(tick(False,curtain,resident,False),(False,'fail'))
        self.assertEqual(tick(False,False,True,True),(True,'group'))
        # Original arrival may be evicted after legitimate geographic relocation.
        self.assertEqual(tick(True,False,False,False),(True,'group'))
if __name__=='__main__':unittest.main()
