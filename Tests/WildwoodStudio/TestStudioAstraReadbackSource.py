from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class Source(unittest.TestCase):
 def test_s06(self):
  s=(R/'StudioWorld.cpp').read_text().split('static void LogAstraUnderstoryScreen',1)[1].split('bool AIsland::StudioMixedWalkWitness',1)[0]
  for x in ('GetInstanceTransform','Item.InitialHeelWorld','SourcePackage','Run.NearTiles','LineTraceComponent','resident_ray_tiles_complete','proxy_only=1 optical=0','supplemental_excluded=1','stock_unchanged=1'):
   self.assertIn(x,s)
  for x in ('AddInstance','DestroyComponent','SetCollisionEnabled','SetActorHiddenInGame','TeleportTo','BuildTile'):
   self.assertNotIn(x,s)
  u=(R/'StudioWorld.cpp').read_text();self.assertIn('HanamiPreview02ArtSurfaceRiparianScope()&&Surface)LogAstraUnderstoryScreen',u)
 def test_s03(self):
  s=(R/'StudioWildGrassNative.cpp').read_text().split('bool FStudioWildGrass::Witness',1)[1].split('void FStudioWildGrass::End',1)[0]
  for x in ('GetInstanceTransform','S.IsBroad(V)','Src.Low','nearest_resident_root_cm','source_sum_not_union=1','shadows_excluded_from_source=1','stock_unchanged=1','HanamiPreview02ArtSurfaceRiparianScope()'):
   self.assertIn(x,s)
  for x in ('AddInstance','DestroyComponent','SetCollisionEnabled','BuildTile','SetScalarParameterValue'):
   self.assertNotIn(x,s)
if __name__=='__main__':unittest.main()
