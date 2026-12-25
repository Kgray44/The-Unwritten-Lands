import math,statistics,sys,unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2];sys.path.insert(0,str(R/"Tools/Verdant/Studio"))
import StudioHumidForestFloorMaterial as M
from StudioGroundMaterial import coverage,height_weights
# Actual f838 single transect habitat; exposure is not logged at each station,
# so test both plausible endpoints, never claim actual rendered weights.
STATIONS=((136.,-64.,.748011,.694086,.132872),(130.429919,-69.570084,.686126,.695563,.130356),(124.815368,-75.184638,.531588,.730482,.073519),(119.127254,-80.872755,.438687,.748209,.043891),(113.461012,-86.539000,.403315,.729640,.043834))
class TestHumidFloor(unittest.TestCase):
 def test_actual_habitat_neutral_height_sensitivity(self):
  for x,y,c,m,r in STATIONS:
   for e in (.2,.8):
    old=height_weights(coverage(m,c,r,e),[.5]*5)
    rows=[M.role_weights(m,c,r,e,x+i*.25,y+j*.25,[.5]*5) for i in range(-16,17) for j in range(-16,17)]
    self.assertTrue(all(min(w)>=-1e-12 and math.isclose(sum(w),1.,abs_tol=1e-9) for w in rows))
    self.assertGreater(statistics.mean(w[2] for w in rows),old[2]+.14)
    self.assertLess(statistics.mean(w[0] for w in rows),old[0]*.57)
    self.assertTrue(all(w[4]>=old[4]-1e-12 for w in rows))
 def test_moss_not_carpet_and_dry_not_repainted(self):
  q=[M.role_weights(.90,.90,.05,.2,i*.15,j*.15,[.5]*5)[5] for i in range(-26,27) for j in range(-26,27)]
  self.assertGreater(statistics.mean(q),.025);self.assertLess(max(q),.22)
  self.assertGreater(sum(v<.003 for v in q)/len(q),.2)
  self.assertTrue(all(M.role_weights(.12,.05,.04,.8,i*.4,j*.4,[.5]*5)==tuple(height_weights(coverage(.12,.05,.04,.8),[.5]*5))+(0.,) for i in range(-6,7) for j in range(-6,7)))
  a=M.role_weights(.7,.65,.1,.3,-2.,1.2,[.2,.5,.8,.6,.4]);b=M.role_weights(.7,.65,.1,.3,-2.000001,1.2,[.2,.5,.8,.6,.4]);self.assertLess(sum(abs(x-y) for x,y in zip(a,b)),.0001)
 def test_source_graph_preserves_real_pbr_and_opt_in(self):
  self.assertEqual(M.TILE_METRES['Rock'],3.)
  self.assertEqual(M.TILE_METRES['GreenMoss'],.45)
  for role in M.LAYERS:
   for component in ('Base.SampleGrad','Normal.SampleGrad','ORH.SampleGrad'):
    self.assertIn(role+component,M.HLSL)
  self.assertIn('GreenMossN*GreenMossW',M.HLSL);self.assertIn('GreenMossP.r*GreenMossW',M.HLSL)
  native=R/'Source/UnwrittenLands/WildwoodStudio';a=(native/'StudioGroundNative.cpp').read_text();s=(native/'StudioHumidFloorScope.h').read_text();route=(native/'StudioRoute.h').read_text()
  self.assertIn('bHumid?HumidFloorMaster',a);self.assertIn('bEcology||bHumid',a);self.assertIn('bTileable||bDuffTileable||bHumid',a)
  self.assertIn('LocalPreviewRequested()',s);self.assertIn('StudioHydraulicCloseWitness',s);self.assertIn('StudioMaterialMatched',s);self.assertIn('TEXT("StudioHumidForestFloorTrial")',route)
  self.assertNotIn('WorldPositionOffset',M.HLSL);self.assertNotIn('PixelDepthOffset',M.HLSL)
if __name__=='__main__':unittest.main()
