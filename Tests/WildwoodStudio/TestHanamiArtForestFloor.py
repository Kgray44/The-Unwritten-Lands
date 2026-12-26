import pathlib,sys,unittest
R=pathlib.Path(__file__).resolve().parents[2];sys.path.insert(0,str(R/"Tools/Verdant/Studio"))
from StudioHanamiArtForestFloor import HLSL,weights
class ArtFloor(unittest.TestCase):
 def test_actual_dark_source_weight(self):
  w=(.2,.3,.1,.05,.05,.1,.15,.05)
  a=weights(w,1.,.7,.05,.15,.85,.6,[.5,.5,.5,.5],1.)
  self.assertAlmostEqual(sum(a),1.);self.assertEqual(a[4],w[4]);self.assertGreater(a[2],.65)
  self.assertEqual(weights(w,0.,.7,.05,.15,.85,.6,[.5]*4,1.),w)
  self.assertEqual(weights(w,1.,.7,.05,.15,.85,.6,[.5]*4,0.),w)
 def test_live_exact_source(self):
  self.assertIn("ArtSourceHeight=float4(SoilP.b,MossLitterP.b,LeafP.b,GreenMossP.b)",HLSL)
  self.assertIn("LeafB*LeafW",HLSL);self.assertIn("LeafN*LeafW",HLSL)
  self.assertIn("LeafP.g*LeafW",HLSL);self.assertIn("LeafP.r*LeafW",HLSL)
if __name__=="__main__":unittest.main()
