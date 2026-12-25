import sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/'Tools/Verdant/Studio'))
from StudioSurfaceReadbackEvidence import TARGETS,shot_proof,compare
BASE='''STUDIO_CAPTURE_READY stage=ForestWide frame=99 shaders=0 assets=0 compiling=0 editor_manager=1 streak=8
STUDIO_MATERIAL_SHOT scene=Forest shot=Wide frame=100 visual=1 buffer=ShadingModel eye=1,2,3 rotation=0,0,0 fov=90 pawn_local_cm=4,5,6
STUDIO_MATERIAL_RENDER_FAMILY frame=101 visual=1 buffer=ShadingModel fixed=1 ev=-4.6 eye=1,2,3 aim=1,0,0
STUDIO_SURFACE_SEASON scene=Forest shot=Wide collection=/Game/Megaplant_Library/RuntimeMaterials/SampleAssets/Materials/MaterialFunctions/MPC_GlobalFoliageActor.MPC_GlobalFoliageActor default_health=0.0 default_season=0.2 live_health=0.0 live_season=0.2 read_only=1
STUDIO_SURFACE_SLOT scene=Forest shot=Wide source=/Game/Mesh.Mesh slot=1 source_material=/Game/Leaf.Leaf effective=/Game/Leaf.Leaf master=/Game/M_Master.M_Master same_source=1 blend=0 two_sided=1 default_lit=1 foliage=1
STUDIO_SURFACE_SLOT_SUMMARY scene=Forest shot=Wide actual_registered=1 unique_bindings=1'''
class SurfaceReadback(unittest.TestCase):
 def test_actual_render_target_and_binding(self):
  r=shot_proof(BASE,'Forest','Wide','ShadingModel',-4.6);self.assertEqual(r['render_frames'],[101]);self.assertEqual(r['actual_bindings'][0]['foliage'],'1')
 def test_reject_requested_only_wrong_pose_readiness_and_duplicate(self):
  for text in (BASE.replace('frame=101 visual=1 buffer=ShadingModel','frame=101 visual=1 buffer=BaseColor'),BASE.replace('aim=1,0,0','aim=0,1,0'),BASE.replace('streak=8','streak=7'),BASE.replace('unique_bindings=1','unique_bindings=2'),BASE.replace('same_source=1','same_source=0'),BASE.replace('live_health=0.0','live_health=nan'),BASE.replace('STUDIO_SURFACE_SEASON','MISSING_SEASON')):
   with self.assertRaises(ValueError):shot_proof(text,'Forest','Wide','ShadingModel',-4.6)
 def test_explicit_allowlist_and_guard_no_user_mode(self):
  native=(ROOT/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text(encoding='utf8');route=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioRoute.h').read_text(encoding='utf8')
  for name in TARGETS:self.assertIn('TEXT("'+name+'")',native)
  self.assertIn('WayfinderTest-Studio-Coverage-SurfaceReadback-',native);self.assertIn('StudioSurfaceReadback',route);self.assertIn('StudioMaterialBuffer=',route);self.assertIn('GetCurrentBufferVisualizationMode()!=FName(*ActualBuffer)',native);self.assertIn('EffectiveMaterial->GetShadingModels()',native);self.assertIn('!BufferDebug&&!SurfaceReadback',native);self.assertIn('SeasonCollection->GetScalarParameterDefaultValue',native);self.assertIn('SeasonLive->GetScalarParameterValue',native);self.assertNotIn('SeasonLive->SetScalarParameterValue',native)
 def test_read_only_author(self):
  src=(ROOT/'Tools/Verdant/Studio/AuditStudioSurfaceMaterials.py').read_text();self.assertNotIn('save_loaded_asset',src);self.assertNotIn('set_editor_property',src);self.assertIn('slot.material_interface',src);self.assertIn('base_snapshot(m)',src);self.assertIn('effective_surface(mat,lib)',src);self.assertIn('sha(manifest)==plan_sha',src)
if __name__=='__main__':unittest.main()
