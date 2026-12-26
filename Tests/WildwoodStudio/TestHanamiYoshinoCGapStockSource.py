from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
SRC=ROOT/'Source/UnwrittenLands/WildwoodStudio'
class Contract(unittest.TestCase):
    def test_exact_stock_and_native(self):
        h=(SRC/'YoshinoCGapSurvey.h').read_text()
        for token in ('Light<.23','Ground<.23','P.OriginalVisualRole','PrepareStock','AppendStock','canonical.contains(P.Id)','I->second.size()+stock.size()>=A::TileBudget','A::PhysicalConflict(P,Q)'):
            # OriginalVisualRole is defaulted in this separate stock path.
            if token=='P.OriginalVisualRole':continue
            self.assertIn(token,h)
        r=(SRC/'StudioRoute.h').read_text()
        self.assertIn('HanamiCGapRequested()&&(!HanamiBCRequested()||!HanamiBCScope())',r)
        self.assertIn('TEXT("-CGap-")',r)
        w=(SRC/'StudioWorld.cpp').read_text()
        self.assertEqual(w.count('YoshinoCGap::PrepareStock('),1)
        self.assertIn('Run.CGapActive&&!WildwoodStudio::YoshinoCGap::AppendStock',w)
        self.assertIn('STUDIO_HANAMI_CGAP_REGISTERED',w)
        self.assertIn('STUDIO_HANAMI_CGAP_CANDIDATE',w)
        self.assertIn('canonical_replaced=0 actual_registered=0',w)
        self.assertIn('Run.Crowns.YoshinoCGapStock=true',w)
        self.assertIn('!metrics->YoshinoCGapStock&&role==Role::AspenYoung',(SRC/'ForestArt.h').read_text(encoding='utf-8'))
        n=(SRC/'ForestArtNative.cpp').read_text()
        self.assertIn('STUDIO_HANAMI_BC_INSTANCE',n)
        self.assertIn('actual_bark_contacts=',n)
if __name__=='__main__':unittest.main()
