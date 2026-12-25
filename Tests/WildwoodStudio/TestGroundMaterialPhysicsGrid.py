"""Synthetic offline checker tests, never native or release evidence."""
from pathlib import Path
import sys,unittest
from unittest.mock import patch
from PIL import Image,ImageDraw
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools/Verdant/Studio"))
from StudioGroundTransmissionMacroEvidence import scene_grid
class Grid(unittest.TestCase):
 def fixture(self):
    rgb=";".join(["0.1,0.2,0.3"]*32)
    raw="\n".join(f"STUDIO_GROUND_SCENE_LINEAR_GRID frame=99 pre=0.5 row={y} x0=16 grid=64,36 eye=0,0,0 aim=1,0,0 rgb={rgb}" for y in range(8,28))
    items={k:{"image":k} for k in ("ShadingModel","BaseColor","Roughness","WorldNormal","SubsurfaceColor")}
    items["Lit"]={"actual_shot_frame":100,"actual_eye":[0,0,0],"actual_aim":[1,0,0],"projected_geometry":[1000,500,1500,1100]}
    sm=Image.new("RGB",(2560,1600),(89,255,89));ImageDraw.Draw(sm).rectangle((1250,780,1350,870),fill=(123,123,230))
    other=Image.new("RGB",(2560,1600),(60,80,30))
    return raw,items,sm,other
 def test_actual_normalized_data_contract(self):
    raw,items,sm,other=self.fixture()
    with patch("StudioGroundTransmissionMacroEvidence.Image.open",side_effect=lambda key:sm if key=="ShadingModel" else other):
        out=scene_grid(raw,items)
    self.assertEqual(out["actual_scene_frame"],99)
    self.assertEqual(out["actual_pre_exposure"],.5)
    self.assertFalse(out["incident_irradiance_claim"])
    self.assertTrue(out["sample_classes"]["TwoSidedFoliage"])
    self.assertEqual(out["sample_classes"]["TwoSidedFoliage"][0]["scene_linear_rgb"],(.1,.2,.3))
 def test_incomplete_grid_fails_closed(self):
    raw,items,_,_=self.fixture()
    with self.assertRaises(AssertionError):scene_grid("\n".join(raw.splitlines()[:-1]),items)
if __name__=="__main__":unittest.main()
