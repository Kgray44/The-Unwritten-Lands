import sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/"Tools"))
from StudioNative import ecology_v2_texture_sources,ground_texture_readback,inspect_scenic

def fixture():
    rows=[]
    for parameter,(asset,size) in ecology_v2_texture_sources().items():
        rows.append(f"STUDIO_GROUND_TEXTURE scene=CoverageForest parameter={parameter} bound=1 source={size}x{size} expected={size} source_exact=1 default=0 resource=1 virtual=0 platform={size}x{size} available_mips=4 resident_mips=4 resident_extent_estimate={size}x{size} asset={asset}")
    rows.append("STUDIO_GROUND_TEXTURES scene=CoverageForest trial=1 bindings=18 source_exact=18 non_default=18 resident=18 unexpected_virtual=0 ready=1")
    return "\n".join(rows)

class EcologyNativeEvidence(unittest.TestCase):
    def test_18_real_bindings(self):
        text=fixture();out=ground_texture_readback(text,("CoverageForest",),True,True)
        self.assertEqual(len(out["CoverageForest"]["parameters"]),18)
        for bad in (text.replace("parameter=GreenMossBase","parameter=MossBase"),
                    text.replace("T_Moss001Base.T_Moss001Base","T_LhMossBase.T_LhMossBase"),
                    text.replace("source=2048x2048","source=32x32"),
                    text.replace("bindings=18","bindings=15"),
                    text.replace("resident=18","resident=17")):
            with self.assertRaises(RuntimeError):ground_texture_readback(bad,("CoverageForest",),True,True)
        with self.assertRaises(RuntimeError):ground_texture_readback(text,("CoverageForest",),True)
        with self.assertRaises(ValueError):ground_texture_readback(text,("CoverageForest",),False,True)

    def test_exact_material_mode(self):
        text="STUDIO_ARRIVAL_PLAN scenic=1 xy_m=0,0 height_m=8 heading=0 mature_near=8 mature_ahead=8 rooted_ahead=8 species_ahead=2 score=1\nSTUDIO_GROUND mode=private_ecology_v2_trial admitted=1 actual=MI_WildwoodStudioGroundEcologyV2 uv_tile_cm=200 channels=moisture_canopy_rock_exposure geometry=unchanged\nSTUDIO_GROUND_VERTEX_COLOR ecological=1 neutral_reference=0"
        self.assertEqual(inspect_scenic(text,1,True,True)["ground_profile"],"ecology_v2")
        with self.assertRaises(RuntimeError):inspect_scenic(text,1,True)
        with self.assertRaises(RuntimeError):inspect_scenic(text.replace("MI_WildwoodStudioGroundEcologyV2","MI_WildwoodStudioGround"),1,True,True)
        old=text.replace("private_ecology_v2_trial","private_height_blend_trial").replace("MI_WildwoodStudioGroundEcologyV2","MI_WildwoodStudioGround")
        self.assertEqual(inspect_scenic(old,1,True)["ground_profile"],"height_blend")

if __name__=="__main__":unittest.main()
