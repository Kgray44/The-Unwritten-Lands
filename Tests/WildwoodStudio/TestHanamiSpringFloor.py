import itertools,math,sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/"Tools/Verdant/Studio"))
from StudioHanamiSpringFloorMaterial import HLSL,PARAMS,weights
class HanamiSpring(unittest.TestCase):
 def test_conservation_and_habitat(self):
  max_turf=0.
  for m,c,r,e in itertools.product((0,.25,.5,.75,1),repeat=4):
   for x,y in ((0,0),(7,11),(-30,15)):
    w=weights(m,c,r,e,x,y,[.2,.6,.4,.7,.4])
    self.assertTrue(all(0<=n<=1 for n in w))
    self.assertAlmostEqual(sum(w),1.)
    if m<=.25 or c>=.85 or r>=.64:self.assertEqual(w[-1],0.)
    if c<=.25:self.assertEqual(w[-2],0.)
    max_turf=max(max_turf,w[-1])
  self.assertGreater(max_turf,.35)
 def test_actual_source_tile_not_color_gain(self):
  for token in ("SpringCoverUV=UV0*0.952380952","SpringCoverBase.SampleGrad","SpringCoverNormal.SampleGrad","SpringCoverORH.SampleGrad","SpringCoverN*SpringCoverW","SpringCoverP.g*SpringCoverW","SpringCoverP.r*SpringCoverW","GreenMossW"):
   self.assertIn(token,HLSL)
  self.assertNotIn("Emissive",HLSL);self.assertEqual(PARAMS["StudioSpringCoverMax"],.88)
 def test_runtime_scope(self):
  s=(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioHanamiSpringFloorScope.h").read_text()
  for token in ("HanamiYoshinoCommandScope()","StudioHanamiMappedV6","StudioHanamiMappedV7","V6==V7","StudioHanamiSpringFloorTrial","-SpringFloor-","WITH_EDITOR && UE_BUILD_DEVELOPMENT","StudioFixedEV=","StudioLightTransport="):
   self.assertIn(token,s)
  n=(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioGroundNative.cpp").read_text()
  for token in ("bSpringFloor?HanamiMappedGroundMaster(Args,MappedPigmentArm)","SpringCoverBase","SpringCoverNormal","SpringCoverORH","global_tint=0 weather_changed=0"):
   self.assertIn(token,n)
 def test_actual_seven_role_residency(self):
  n=(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioGroundNative.cpp").read_text(encoding="utf8")
  w=(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioGroundTextureWitness.h").read_text(encoding="utf8")
  branch=n[n.index("bool GroundTextureReadback"):];self.assertIn("HanamiSpringFloorScope(Args)",branch)
  self.assertIn("Current->GetMaterial()->GetPathName()==HanamiMappedGroundMaster(Args,MappedPigmentArm)",branch)
  self.assertIn("TrialMatches(Current,true,false,0,true,true)",branch)
  self.assertIn("ObserveGroundTextures(Current,true,*Stage,Log,true,true,true,MeadowArm>=0)",branch)
  self.assertIn("ExactGraph&&(MeadowArm<0||MeadowMatches(Current,float(MeadowArm)))&&Witness.Bindings==(MeadowArm>=0?24:21)&&Witness.Ready()",branch)
  self.assertIn("SpringCoverBase",w);self.assertIn("SpringCoverNormal",w);self.assertIn("SpringCoverORH",w)
  self.assertIn("Resident==Bindings",w);self.assertIn("!bUnexpectedVirtual",w)
  scopes=(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioHanamiSpringFloorScope.h").read_text(encoding="utf8")
  self.assertIn("Arm<0?HanamiSpringFloorMaster:HanamiMeadowSurfaceArm(Args)>=0?HanamiMeadowSurfaceMaster",scopes)
  self.assertIn("HanamiPreview02Has(HanamiPreview02::GreenMap)?1:-1",scopes)
  for role in ("MeadowBase","MeadowNormal","MeadowORH"):self.assertIn(role,n)
  ui=(ROOT/"Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp").read_text(encoding="utf8")
  self.assertIn("if(!Site->StudioGroundTextureReadback(GroundStage,false))",ui)
  self.assertIn("Site->StudioGroundTextureReadback(GroundStage,true)",ui)
 def test_native_author_has_fresh_and_no_old_write(self):
  s=(ROOT/"Tools/Verdant/Studio/AuthorHanamiSpringFloor.py").read_text()
  for token in ("replace_existing=False","FRESH_NATIVE_HANAMI_SPRING_FLOOR_GRAPH_PASS_PENDING_RENDER","old_packages==","len(files)==4","len(names)==len(nodes)==len(outputs)==33","TC_NORMALMAP","TC_MASKS","Dimensions","MP_EMISSIVE_COLOR"):
   self.assertIn(token,s)
if __name__=="__main__":unittest.main()
