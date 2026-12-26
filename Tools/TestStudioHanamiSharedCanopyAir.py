from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]/'Source/UnwrittenLands'
class SharedCanopy(unittest.TestCase):
 def test_actual_registration_and_retirement(self):
  s=(R/'WildwoodStudio/StudioWorld.cpp').read_text()
  for x in ('CaptureCanopyAir','Tile.SeatedItems','I.Component->IsRegistered()','GetInstanceTransform','Asset->GetOutermost()->GetName()!=Source','RootReach','Seen.Num()==Expected.Num()','Run.CanopyAirTiles.Add','Run.CanopyAirTiles.Remove','Cached->IdDigest!=(**Actual).IdDigest','Accum.Finish(true,Revision,Roster|1ull)'):
   self.assertIn(x,s)
 def test_shared_owner(self):
  s=(R/'Atmosphere/WorldAir.cpp').read_text();h=(R/'WildwoodStudio/StudioSharedCanopyAirScope.h').read_text()
  for x in ('q.CanopyKnown=false','q.CanopyShade=StudioCanopy.Shade','q.CanopyHeightM=StudioCanopy.HeightM','q.Id.CanopyRevision=StudioCanopy.Revision','ReadStudioCanopyAir(*this,X,Y)','shade=Origin.Known?Origin.Shade:0.','Atmosphere::Sample(q,Height,SourceHeat)'):
   self.assertIn(x,s)
  self.assertIn('HanamiPreview02ArtOverhaul()&&HanamiPreview02GroupedScope()',h)
  self.assertNotIn('Out.Wind.x*=',s)
if __name__=='__main__':unittest.main()
