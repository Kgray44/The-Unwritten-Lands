from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]/"Source/UnwrittenLands/WildwoodStudio"
C=(R/"PNMeadowConnectedBladeSeat.h").read_text()
class ConnectedBladeSource(unittest.TestCase):
 def test_true_source_rigid_seat(self):
  for t in ('std::array<G::Root,2> Bottom{},Emergence{}','Difference(W::Offset(B,S.Bottom[I]),HC)','Difference(W::Offset(B,S.Emergence[I]),HC)','X-HC.X,Y-HC.Y,(Low+High)*.5-HC.Z','ExistingRoots.Clears(Roots)','RootClear(RX,RY,.004)','W::MaxBurial','W::MinEmergence'):
   self.assertIn(t,C)
 def test_shared_real_budget_and_stock(self):
  for t in ('Limit.Roots-Used.Roots<2','Used.Roots+=2','Used.Source+=Tris;Used.Fallback+=Tris','W::Density(Q,Sun(RX,RY,Q),Slow)','ExistingRoots.Add(Roots)'):
   self.assertIn(t,C)
  self.assertNotIn('LoadObject',C)
 def test_one_owner_infill(self):
  a=(R/"PNMeadowConnectedBladeInfill.h").read_text(); n=(R/"StudioWildGrassNative.cpp").read_text(); h=(R/"PNConnectedBladeSources.h").read_text()
  for t in ("MaxCombinedUnits=16000","NearBladeUnits=400","MediumBladeUnits=260","GlobalLimit.Roots>W::MaxRoots","GlobalLimit.Fallback>W::MaxFallback","RootIndex Roots","Roots.Add(R)","W::Density(H,L,Slow)","W::Seam","Place(S,C.Id"):
   self.assertIn(t,a)
  for t in ("StudioHanamiPNConnectedInfill","-PNInfill-","PNConnectedBladeApproved::SealCount!=36","S.MaterialFor(V)","PN::BuildInfill","STUDIO_PN_CONNECTED_TILE","actual_root_endpoints","projected_alpha_unmeasured=1","S.PNWind.Advance","X.Origin"):
   self.assertIn(t,n)
  self.assertIn("SealCount=0",h)
 def test_native_shared_owner_order_and_diagnostic_gain(self):
  n=(R/"StudioWorld.cpp").read_text();w=(R/"StudioPNConnectedBladeWind.h").read_text()
  self.assertLess(n.index("if(ImmediateGrassWind)WildwoodStudio::ForestArt::SetStudioWind"),n.index("Run.WildGrass.Tick"))
  self.assertIn("if(!ImmediateGrassWind)WildwoodStudio::ForestArt::SetStudioWind",n)
  for t in ("CurrentStudioWind,Now,Run.PopulationSeed","NeedsCurrentWindSample()"):self.assertIn(t,n)
  for t in ("PNConnectedBladeWindLaw::Map(V.X,V.Y,LastD)","gain_saturated=%d","shared_mpc_current_owner_mismatch","directional_optical=0"):self.assertIn(t,w)
  self.assertNotIn("V.Size()>6.",w)
  law=(R/"PNConnectedBladeWindLaw.h").read_text()
  self.assertIn("std::min(Speed,ReviewedGainRangeMps)/ReviewedGainRangeMps",law)
  self.assertIn("std::hypot(X,Y)",law)
 def test_world_fixed_open_area_allocator(self):
  p=(R/"HanamiWildGrassPlan.h").read_text();n=(R/"StudioWildGrassNative.cpp").read_text()
  for t in ("OpenAreaGoal=.15","OpenCoverageGoal","H.Exposure<=.34","OpenAreaCellGoals","CellProjection[C0.Cell]>=CellGoal[C0.Cell]","AreaPerRoot","-MinBurial"):
   self.assertIn(t,p+n)
  for t in ("StudioHanamiWildGrassHighArea","-OpenArea-","NearHighRootReserve","NearBaselineRoots","NearHighFallbackReserve","NearHighSourceReserve","W::MaxUnits-TallUsed","STUDIO_HANAMI_WILD_GRASS_OPEN_AREA_STATION","radius_m=10","source_projection_not_union=1"):
   self.assertIn(t,n)
 def test_far_same_source_residual_owner(self):
  a=(R/"HanamiArtFarGrassStock.h").read_text();n=(R/"StudioWildGrassNative.cpp").read_text();g=(R/"HanamiWildGrassPlan.h").read_text()
  for t in ("MaxChunks=32","MaxFar{384,8192,250000,2400000}","!Primary(K,Focus,Ahead)","BlocksPrimary","W::MaxRoots-All.Roots","W::MaxFallback-All.Fallback","W::MaxSource-All.Source"):
   self.assertIn(t,a)
  for t in ("StudioHanamiWildGrassFar","-FarGrass-","T->Far","ReadyAt(Focus,true)","S.ConnectedInfill&&!FarJob","HG::Residual","STUDIO_HANAMI_WILD_GRASS_FAR_TILE","actual_canonical_near_missing_halo","primary_stock_first=1","same_material=1 shared_owner=1"):
   self.assertIn(t,n)
  self.assertIn("FarOnly&&(Light0<.56||H.Exposure<=.34)",g)
  self.assertIn("FarOnly&&(QL<.56||Q.Exposure<=.34)",g)
if __name__=="__main__":unittest.main()
