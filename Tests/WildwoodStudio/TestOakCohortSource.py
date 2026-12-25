import pathlib,unittest,tempfile,json,hashlib
from OakCohortEvidence import OakProof,OBJECT,SOURCE
ROOT=pathlib.Path(__file__).resolve().parents[2]
class OakSource(unittest.TestCase):
 def test_source(self):
  p=(ROOT/"Source/UnwrittenLands/WildwoodStudio/ForestArt.h").read_text(encoding="utf8")
  n=(ROOT/"Source/UnwrittenLands/WildwoodStudio/ForestArtNative.cpp").read_text(encoding="utf8")
  r=(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioRoute.h").read_text(encoding="utf8")
  self.assertIn("GroundCelandine,OakCohort,Yoshino,Count",p);self.assertIn("if(geological&&metrics->OakCohort)",p)
  self.assertIn("crowns.insert(crowns.end(),Extra.begin(),Extra.end())",p);self.assertIn("if(c.Kind==Role::OakCohort||c.Kind==Role::Yoshino)continue",p)
  self.assertIn("ApprovedWoodProfile",n);self.assertIn("actual_trunk_query=1 mesh_query=0",n);self.assertIn("ProviderFor",n);self.assertIn("AdmitOakCohort(Measured,Error,Wind)",n);self.assertNotIn("AdmitOakCohort(Measured,Error)",n)
  self.assertIn("if(PveGapSurveyRequested()||OakCohortRequested()||HanamiYoshinoRequested())return false",r)
 def test_unapproved(self):
  p=OakProof()
  with self.assertRaises(ValueError):p.line("STUDIO_OAK_COHORT_TILE tile=0,0 sampled=9 habitat=1 clearance_rejected=0 accepted=1")
 def test_actual_receipt_contract(self):
  # Pure parser fixture only; no native result or approval is emitted.
  with tempfile.TemporaryDirectory(dir=ROOT) as d:
   f=pathlib.Path(d)/"fixture.json";f.write_text(json.dumps(dict(status="EXACT_PRIVATE_OAK_COHORT_NATIVE_WOOD_APPROVED",source_object=OBJECT,release_eligible=False,proxy_radius_m=.15,proxy_half_height_m=1.)))
   q=OakProof(f);h=hashlib.sha1(f.read_bytes()).hexdigest()
   q.line(f"STUDIO_OAK_COHORT_SOURCE source={OBJECT} bones=636 groups=3 width_m=4.567056 depth_m=4.251981 height_m=17.686819 root_cm=-.279663 proxy_radius_m=.150000 proxy_half_m=1.000000 receipt_sha1={h} original_materials=1")
   q.line("STUDIO_OAK_COHORT_INSTANCE tile=0,0 id=1234567890abcdef x_m=8.0 y_m=8.0 z_m=1.0 scale=1 proxy_radius_cm=15.0 proxy_half_cm=100.0 actual_registered=1 actual_pose=1 actual_trunk_query=1 mesh_query=0")
   q.batch(23,0,SOURCE,1,2);q.line("STUDIO_OAK_COHORT_TILE tile=0,0 sampled=9 habitat=1 clearance_rejected=0 accepted=1")
   q.tile(0,0,True,{(23,0,2):1});self.assertEqual(q.finish()["actual_oak_cohort"]["unique_ids"],1)
   with self.assertRaises(ValueError):q.batch(23,0,SOURCE,1,2)
if __name__=="__main__":unittest.main()
