import sys,hashlib,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/"Tools/Verdant/Studio"))
import StudioDuffTileableRockMaterial as C
from StudioDuffBedsMaterial import HLSL as OLD,TILE_METRES as OLD_TILES,PARAMS
class TestDuffTileable(unittest.TestCase):
 def test_exact_rock_only_shader(self):
    self.assertEqual(C.HLSL.replace(C.new,C.old,1),OLD)
    self.assertEqual(C.HLSL.count(C.new),1)
    self.assertEqual(C.TILE_METRES,{**OLD_TILES,"Rock":3.0})
    self.assertEqual(C.PARAMS,PARAMS)
    self.assertEqual(set(C.ROCK_BINDINGS),{"RockBase","RockNormal","RockORH"})
    self.assertEqual(hashlib.sha256(C.HLSL.encode()).hexdigest(),"c9b2846ee82026dd9278d12cb591db6bf359b508deb89f5ed747824b524bb138")
 def test_private_owner_and_source_preservation(self):
    root=ROOT/"Source/UnwrittenLands/WildwoodStudio"
    s=(root/"StudioDuffBedsScope.h").read_text();g=(root/"StudioGroundNative.cpp").read_text()
    p=(root/"StudioPhotographicHeightReliefNative.h").read_text();r=(root/"StudioRoute.h").read_text()
    for k in ("StudioDuffTileableRockTrial","StudioHydraulicWitness","StudioHydraulicCloseWitness","StudioSlopeFaceWitness","StudioMaterialMatched","LocalPreviewRequested","PhotoRelief-TileableRock-"):
      self.assertIn(k,s)
    self.assertIn("if(bDuffTileable&&!DuffTileableRockScope(Args))return nullptr",g)
    self.assertIn("bTileable||bDuffTileable",g)
    self.assertIn("bDuffTileable?DuffTileableMaster",g)
    self.assertIn("SamePBR(Ground,*Derivative)",p)
    self.assertIn("DuffTileablePhotoMaster:RebasedMaterialPath",p)
    self.assertIn('TEXT("StudioDuffTileableRockTrial")',r)
    a=(ROOT/"Tools/Verdant/Studio/AuthorStudioDuffTileableRock.py").read_text()
    for k in ("ea.duplicate_asset(OLD[variant][0],dest)","sum(expected[k]!=source[k] for k in source)==3","originals()[0]==stage","row==old"):
      self.assertIn(k,a)
    self.assertIn('tags.get("Dimensions", "")',a)
    self.assertIn('assert imported=="2048x2048"',a)
    self.assertIn("platform={platform}",a)
    self.assertIn("bSlopeWitness&&DuffTileableRockComparisonScope(Args)",g)
    self.assertIn('(!bDuffSlopeComparison&&!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("WayfinderTest-Studio-Coverage-SteepSlope-")))',g)
    self.assertIn('Name.EndsWith(Trial?TEXT("-DuffTileable"):TEXT("-DuffAtlas"))',s)
    self.assertIn('FParse::Param(Line,TEXT("StudioDuffTileableRockTrial"))&&DuffTileableRockComparisonScope(Line)',s)
    self.assertIn('!LexTryParseString(EV,*EVText)',s)
    self.assertIn('STUDIO_DUFF_TILEABLE_ROCK_SCOPE admitted=1 tileable=%d same_cpu_slope_witness=1 full_hydraulic=1',g)
    self.assertNotIn("SetActorLocation",g)
if __name__=="__main__":unittest.main()
