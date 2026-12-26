from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]/"Source/UnwrittenLands/WildwoodStudio"
C=(R/"StudioWildGrassNative.cpp").read_text();W=(R/"StudioWorld.cpp").read_text();P=(R/"HanamiWildGrassPlan.h").read_text()
class WildGrass(unittest.TestCase):
 def test_one_owner_and_curtain(self):
  for t in ("HanamiPreview02ArtOverhaul()","Run.WildGrass.Active()","HanamiWildGrass::ReplaceLegacy(Plan)","Run.WildGrass.ReadyAt(K)","Run.WildGrass.Remember(Key,Canopy,Plan)","StudioRun->WildGrass.End(*this)"):
   self.assertIn(t,W)
  self.assertIn("I.Kind==A::Role::Grass",P)
 def test_original_root_seating(self):
  for t in ("SealCount!=20","Data.size()!=6","IsNaniteEnabled()","GetNumTriangles(0)","GetMaterial(0)->GetPathName()","LineTraceComponent","Below<.1||Below>3.5||Above>-.4","GetInstanceTransform","S.Interaction.Advance()","02 - Wind Direction","03 - Wind Intensity","Work<128"):
   self.assertIn(t,C)
  for t in ("MinBurial=.003,MaxBurial=.033,MinEmergence=.006","U.HeightM-E.Z+MinEmergence","Across.Clears(Roots)","Density(H,Light0,Slow)","L.Pass<R.Pass"):
   self.assertIn(t,P)
 def test_outer_halo_clips_only_exact_signed_world(self):
  self.assertIn("const auto K=Key+FIntPoint(X,Y);if(K.X< -16||K.X>=16||K.Y< -16||K.Y>=16)continue;const auto* N=S.Near.Find(K);",C)
  self.assertIn("if(!N||!C){Complete=false;continue;}",C)
  self.assertIn("if(!Complete)continue;",C)
 def test_opt_in_stable_prefix_and_complete_visible_ring(self):
  for t in ('StudioHanamiWildGrassSettledPrefix','(Medium||S.SettledPrefix)?2:1','S.Dirty.Contains(K)','T->Near!=(Distance(K,Focus)<=1)','gpu_visible_verified=0','eligible_samples_are_prefix=1','registered_not_gpu_visible=1'):
   self.assertIn(t,C)
  for t in ('StablePrefix?StableNear:Limit','if(!Spend(Actual,Limit,S))return Out;','Out.Cost.Units>=StableMedium.Units','Weight>=.60','DenseAnchorMax=8,DensePerAnchor=12','Across.Clears(Roots)'):
   self.assertIn(t,P)
 def test_source_and_fallback_budgets(self):
  self.assertIn("MaxRoots=32000,MaxFallback=1200000,MaxSource=12000000",P)
  self.assertIn("actual_registered=1 optical=0",C)
  self.assertIn("NearDone",C)
if __name__=="__main__":unittest.main()
