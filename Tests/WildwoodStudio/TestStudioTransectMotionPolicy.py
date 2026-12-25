import unittest,re,math
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
class Contract(unittest.TestCase):
 def test_native_actual_owner_and_stationary(self):
    m=(ROOT/'WildwoodStudio/StudioTransectMovementWitness.cpp').read_text();p=(ROOT/'WildwoodStudio/StudioTransectMotionPolicy.h').read_text();u=(ROOT/'UI/WayfinderStudioCoverageReview.cpp').read_text()
    self.assertIn('OnCharacterMovementUpdated.AddDynamic',m);self.assertIn('OnCharacterMovementUpdated.RemoveDynamic',m);self.assertIn('Move->bJustTeleported',m);self.assertIn('FVector::Dist2D(OldLocation,PreviousEnd)',m);self.assertIn('double(DeltaSeconds)',m)
    self.assertIn('E.ChainM>.08||E.ChainZ>.15',p);self.assertIn('E.TeleportOrCorrection&&(E.TravelM>.08||E.TravelZ>.15)',p);self.assertIn('E.TravelM>E.MaxSpeedMps*E.SimulationSeconds*1.16+.08',p)
    self.assertIn('MotionOwner->LockCapture()',u);self.assertIn('PC->SetIgnoreMoveInput(Ignore)',u);self.assertIn('MotionOwner->ReadCurrent',u);self.assertIn('SettledFrame()',u)
 def test_time_bound_actual_expression(self):
    s=(ROOT/'WildwoodStudio/StudioTransectMotionPolicy.h').read_text();expr=re.search(r'E.TravelM>(E.MaxSpeedMps\*E.SimulationSeconds\*1\.16\+\.08)',s)[1]
    from types import SimpleNamespace
    E=SimpleNamespace(MaxSpeedMps=4.3,SimulationSeconds=.54)
    self.assertGreater(eval(expr,{'__builtins__':{}},{'E':E}),2.1);E.SimulationSeconds=.016;self.assertLess(eval(expr,{'__builtins__':{}},{'E':E}),2.1)
    self.assertIn('M<=.08&&Z<=.12',s)
if __name__=='__main__':unittest.main()
