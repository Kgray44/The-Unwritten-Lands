import unittest,copy,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import GroundEcologyV3Evidence as P
class TestV3Evidence(unittest.TestCase):
 def test_18_vs_15_exact_source(self):
    self.assertEqual(len(P.texture_sources("V1")),15);self.assertEqual(len(P.texture_sources("V3")),18)
    rows=[]
    for key,(path,n) in P.texture_sources("V3").items():
      rows.append(f"STUDIO_GROUND_TEXTURE scene=CoverageForest parameter={key} bound=1 source={n}x{n} expected={n} source_exact=1 default=0 resource=1 virtual=0 platform={n}x{n} available_mips=12 resident_mips=12 resident_extent_estimate={n}x{n} asset={path}")
    rows.append("STUDIO_GROUND_TEXTURES scene=CoverageForest trial=1 bindings=18 source_exact=18 non_default=18 resident=18 unexpected_virtual=0 ready=1")
    data="\n".join(rows);self.assertEqual(len(P.textures(data,"Forest","V3")),18)
    for corrupt in (data.replace("T_Moss001Base.T_Moss001Base","Wrong.Wrong"),data.replace("resident_mips=12","resident_mips=11",1),data.replace("source_exact=1","source_exact=0",1)):
      with self.assertRaises(ValueError):P.textures(corrupt,"Forest","V3")
 def test_real_buffer_and_camera_ev_required(self):
    data="""STUDIO_MATERIAL_SHOT scene=Forest shot=Ground frame=100 visual=1 buffer=BaseColor eye=1,2,3 rotation=0,0,0 fov=80 pawn_local_cm=0,0,0
STUDIO_CAPTURE_READY stage=ForestGround frame=100 shaders=0 assets=0 compiling=0 editor_manager=1 streak=8
STUDIO_MATERIAL_RENDER_FAMILY frame=101 visual=1 buffer=BaseColor fixed=1 ev=-4.6 eye=1,2,3 aim=1,0,0"""
    self.assertEqual(P.verify_shot(data,"Forest","Ground","WeightsA",-4.6)["frame"],100)
    wide=data.replace("shot=Ground","shot=Wide").replace("stage=ForestGround","stage=ForestWidePostDiagnostic")
    self.assertEqual(P.verify_shot(wide,"Forest","Wide","WeightsA",-4.6)["frame"],100)
    with self.assertRaises(ValueError):P.verify_shot(wide.replace("WidePostDiagnostic","Wide"),"Forest","Wide","WeightsA",-4.6)
    for bad in (data.replace("buffer=BaseColor","buffer=Lit",1),data.replace("buffer=BaseColor fixed","buffer=None fixed"),data.replace("ev=-4.6","ev=-4.4"),data.replace("eye=1,2,3 aim","eye=100,2,3 aim"),data.replace("streak=8","streak=7")):
      with self.assertRaises(ValueError):P.verify_shot(bad,"Forest","Ground","WeightsA",-4.6)
 def test_arm_match_and_distinct_images(self):
    arms={}
    for mode in P.ARMS:
      scenes={}
      for scene in P.SCENES:
        scenes[scene]={"anchor":"same","weather":"same","physical_light":{"KEY":"same"},"grade":"same","neighbor":(1,2,3),"shots":{shot:{"eye":(1,2,3),"rotation":(4,5,6),"pawn":(7,8,9),"fov":70,"image":{"sha256":mode+scene+shot}} for shot in P.SHOTS}}
      arms[mode]={"world":"same","scenes":scenes}
    self.assertIn("PENDING_ART_REVIEW",P.compare(arms)["status"])
    bad=copy.deepcopy(arms);bad["WeightsB"]["scenes"]["Raised"]["shots"]["Ground"]["eye"]=(1,102,3)
    with self.assertRaises(ValueError):P.compare(bad)
    bad=copy.deepcopy(arms);bad["V3"]["scenes"]["Forest"]["shots"]["Wide"]["image"]["sha256"]=bad["V1"]["scenes"]["Forest"]["shots"]["Wide"]["image"]["sha256"]
    with self.assertRaises(ValueError):P.compare(bad)
if __name__=="__main__":unittest.main()
