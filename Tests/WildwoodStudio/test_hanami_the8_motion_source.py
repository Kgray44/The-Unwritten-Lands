import pathlib,unittest
R=pathlib.Path(__file__).resolve().parents[2];W=R/'Source/UnwrittenLands/WildwoodStudio'
class Motion(unittest.TestCase):
 def test_actual_fixed_heading_no_si_claim(self):
  s=(W/'StudioHanamiThe8MotionNative.h').read_text()
  for x in ('P.Variant<1||P.Variant>2','Owner.WindAt(Now)','Owner.SampleAtmosphere','WindVelocity','Provider.R,Provider.G','Local.GetSafeNormal()','FVector2D::Distance(Direction,Basis)>.025','MID->SetScalarParameterValue(Rot[0],Calm?0.f:Authored[0])','Phase,P1','Horizontal,P2','Authored[]={.03f,0.f,10.f,.009174f}','AnyMaterialHasWorldPositionOffset()','amplitude_si_calibrated=0'):
   self.assertIn(x,s)
  self.assertEqual(s.count('SetScalarParameterValue'),1)
  self.assertNotIn('SetWorldTransform',s)
 def test_exact_scope_and_source_no_new_stock(self):
  s=(W/'StudioHanamiThe8FloorNative.cpp').read_text()
  self.assertIn('Motion!=FParse::Value',s);self.assertIn('Contains(TEXT("-Motion-"))',s)
  r=(W/'StudioRoute.h').read_text();self.assertIn('StudioHanamiThe8MotionWitness',r)
  u=(R/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text().split('if(WildwoodStudio::HanamiThe8FloorNative::Requested())',1)[1].split('if(FParse::Param(Args,TEXT("StudioMixedForestWalk"))',1)[0]
  for x in ('PriorMotionWind=Site->WindVelocity','RestoreWind();','MotionControl.Observe(*Site,*Specimen.Get(),Placement,MotionArm,false)','if(++Arm<8)','if(Variant>=2)','amplitude_si_calibrated=0','source_root_pixel','source_tip_pixel','if(!Motion)UE_LOG'):
   self.assertIn(x,u)
  self.assertNotIn('AddInstance(',u)
if __name__=='__main__':unittest.main()
