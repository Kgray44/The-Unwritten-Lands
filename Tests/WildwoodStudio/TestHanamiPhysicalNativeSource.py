from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class HanamiPhysicalNative(unittest.TestCase):
 def test_empty_shallow_role_is_only_optional_exact_section(self):
  n=(ROOT/'StudioWaterNative.h').read_text();r=(ROOT/'StudioHydraulicWitness.h').read_text()
  self.assertIn('if(Indices.empty())return OptionalEmptyShallow',n)
  self.assertIn('HydraulicSectionIndices(Geometry,Role),Expected,Role==2)',n)
  self.assertIn('Component.CreateMeshSection_LinearColor(Role,Pos,Expected.LocalIndices',n)
  self.assertIn('HydraulicSectionIndices(ExpectedRoles,Role),Expected,Role==2)',r)
  self.assertIn('TrulyEmpty=Section->ProcVertexBuffer.IsEmpty()&&Section->ProcIndexBuffer.IsEmpty()',r)
  self.assertIn('if(TrulyEmpty){if(Role!=2)return false;continue;}',r)
  self.assertIn('VerifyHydraulicSectionSource(Sea,Role,ExpectedHydraulics,Expected)',r)
  self.assertIn('if((Role==1&&Out.RoleWet[Role]==0)||(Role==2&&Out.RoleWet[Role]!=0))return false',r)
 def test_actual_family_route_has_registered_hydraulic_and_terrain_witness(self):
  w=(ROOT/'StudioWorld.cpp').read_text()
  for tok in ('HanamiLakeCenter','HanamiFallsTop','HanamiFallsFoot','HanamiOutlet','HanamiBank','StudioHydraulicWaterWitness(Q,Label)','Surface->LineTraceComponent(Hit','STUDIO_HANAMI_DRY_GEOGRAPHY','actual_collision=1 actual_dry=1 access_qualified=0','STUDIO_HANAMI_WATER_HEAD','flow_solved=0'):self.assertIn(tok,w)
 def test_actual_hardware_motion_and_original_texture_no_forcing(self):
  w=(ROOT/'StudioWorld.cpp').read_text();ui=(ROOT.parent/'UI/WayfinderStudioCoverageReview.cpp').read_text()
  for tok in ('STUDIO_HANAMI_TEXTURE','CherryTextures.Num()!=4','actual_bound=1','forced=0','GetNumResidentMips()'):self.assertIn(tok,w)
  for tok in ('STUDIO_HANAMI_LIGHT','r.Lumen.HardwareRayTracing','STUDIO_HANAMI_PERF','RHIGetGPUFrameCycles(0)','capture=0','graphics_budget_bytes'):self.assertIn(tok,ui)
if __name__=='__main__':unittest.main()
