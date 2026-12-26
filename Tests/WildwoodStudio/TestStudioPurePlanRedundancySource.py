import pathlib,unittest
R=pathlib.Path(__file__).resolve().parents[2]
S=(R/'Source/UnwrittenLands/WildwoodStudio/ForestArt.h').read_text(encoding='utf8')
class PurePlan(unittest.TestCase):
 def test_v9_reuses_only_identical_readonly_operands(self):
  self.assertIn('if(M::Eligible(H,L,R))Patches.push_back({I,J,X,Y,.72*R+.20*L+.08*Unit(Id),Id});',S)
  self.assertIn('if(!Parent(X,Y))continue;const Site H=sample(X,Y);if(Eligible(X,Y,H))Area+=AreaStep*AreaStep;',S)
  self.assertIn('const double L=Light(X,Y,H);if(!M::Eligible(H,L,Patch(X,Y))||!Safe(H,.40,1.4))continue;',S)
 def test_signature_dry_geometry_and_strict_intent_unchanged(self):
  self.assertIn('if(metrics->YoshinoConnectedGroves?B.SignatureGroveIntent<=.35:B.SignatureCore<=.18)continue;\n                if(!CherrySeat(X,Y,H))continue;',S)
  self.assertIn('Q=sample(X+U*DX,Y+U*DY);if(!Safe(Q,.60,1.9)||Q.Wet||Q.WaterDepthM>.001)',S)
  self.assertIn('if(Q.Biome.SignatureGroveIntent>.35&&Q.Biome.YoshinoShare>0.&&CherrySeat(X+DX,Y+DY,Q))++Neighbors;',S)
if __name__=='__main__':unittest.main()
