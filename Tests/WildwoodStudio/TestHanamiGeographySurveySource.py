import pathlib,unittest
from HanamiGeographySurveyEvidence import inspect
ROOT=pathlib.Path(__file__).resolve().parents[2]
def fixture():
 names=["IslandCrown","IslandLanding","Meadow","Ridge"]+[f"IslandRing{i:02d}"for i in range(16)]+[f"{k}{i:02d}"for k in ("Inlet","Outlet")for i in range(5)]
 lines=[]
 for i,k in enumerate(names):
  wet=i>=4;stage=20+(int(k[-2:]) if k.startswith("Inlet")else -int(k[-2:])if k.startswith("Outlet")else 0)
  lines.append(f"STUDIO_HANAMI_GEOGRAPHY_SURVEY_POINT name={k} xy_m={i},0 expected_wet={int(wet)} actual_wet={int(wet)} height_m={stage-int(wet)} water_m={stage} depth_m={int(wet)} grade=.1 native_water_faces={int(wet)} water_mesh_error_cm=.01 terrain_error_cm=.01 owner_error_cm=.01 water_contact_error_cm=.01 actual_collision=1 actual_contact={int(wet)} pass=1 access_qualified=0")
 lines.append("STUDIO_HANAMI_GEOGRAPHY_SURVEY_RESULT points=30 ring=16 dry=4 inlet=5 outlet=5 pass=1 physical_point_samples_only=1 walk_access=0 island_tree=0 optical_reveal=0 flow_solved=0 release=0")
 return "\\n".join(lines)
class Source(unittest.TestCase):
 def test_scope(self):
  route=(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioRoute.h").read_text(encoding="utf8")
  self.assertIn('TEXT("StudioHanamiGeographySurvey"))&&!HanamiYoshinoCommandScope()',route)
  self.assertIn('Flag:{TEXT("StudioHanamiGeographySurvey")',route)
  w=(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp").read_text(encoding="utf8").split('if(FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiGeographySurvey")))',1)[1].split('if(!SurveyOK)return false;',1)[0]
  for token in ("Sea->GetProcMeshSection","ProcVertexBuffer","ProcIndexBuffer","Run.Mesh.Query","Surface->LineTraceComponent","StudioGround(At","Sample.NativeFaces==0","Sample.NativeFaces>0","int32(Contact.Valid)","walk_access=0 island_tree=0 optical_reveal=0 flow_solved=0"):
   self.assertIn(token,w)
  self.assertNotIn("TeleportTo",w);self.assertNotIn("CreateMeshSection",w)
 def test_parser(self):
  raw=fixture().replace("\\n","\n");r=inspect(raw);self.assertEqual(len(r["points"]),30);self.assertFalse(r["continuous_topology_qualified"])
  for bad in (raw.replace("name=IslandLanding","name=IslandCrown"),raw.replace("native_water_faces=1","native_water_faces=0",1),raw.replace("actual_contact=0","actual_contact=1",1),raw.replace("walk_access=0","walk_access=1")):
   with self.assertRaises(ValueError):inspect(bad)
if __name__=="__main__":unittest.main()
