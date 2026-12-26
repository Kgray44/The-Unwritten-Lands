import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class FineEcotoneSource(unittest.TestCase):
 def test_scope_and_ledger(self):
  c=(R/"StudioWildGrassNative.cpp").read_text();h=(R/"PNMeadowConnectedBladeInfill.h").read_text()
  for x in ["FineEcotone=false","StudioHanamiPNFineEcotone","-FineEcotone-","Next->ConnectedInfill","PN::FineRootReserve(S.LowSward,S.FineEcotone,Roots)","STUDIO_HANAMI_PN_FINE_ECOTONE","actual_registered=1 unchanged_source=1 shared_root_budget=1 optical=0"]:self.assertIn(x,c)
  for x in ["FineNearUnits=200,FineNearEndpoints=400","if(FineEcotone&&(!Near||!SparseTallAccents))return Out","W::Density(H,Light,Slow)","Place(S,Id,X,Y","Roots,Out.Total,GlobalLimit","std::any_of(Out.Seats.begin()"]:self.assertIn(x,h)
 def test_original_prefix_and_no_new_owner(self):
  h=(R/"PNMeadowConnectedBladeInfill.h").read_text();a=h.index("const unsigned UnitCap=SparseTallAccents");b=h.index(" if(FineEcotone){",a)
  self.assertGreater(b,a);self.assertIn("SparseTallAccents&&Near?48u",h[a:b])
  self.assertNotIn("NewObject",h)
if __name__=="__main__":unittest.main()
