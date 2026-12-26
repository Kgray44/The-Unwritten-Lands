import sys,unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(R/'Tools/Verdant/Studio'))
from StudioHanamiArtOpenSubstrate import weights,extend_exact_current
from StudioHanamiArtForestFloor import HLSL
class OpenSubstrate(unittest.TestCase):
    def test_role_transfers(self):
        w=(.09,.01,.04,.02,.80,.01,.02,.01)
        q=weights(w,1.,.05,.1,1.)
        self.assertGreater(q[7],.70);self.assertGreater(q[4],0.)
        for args in [(1.,.05,.8,1.),(1.,.9,.1,1.),(0.,.05,.1,1.),(1.,.05,.1,0.)]:
            self.assertEqual(weights(w,*args),w)
        for j in range(11):
            for k in range(11):
                q=weights(w,j/10,k/10,.35,1.)
                self.assertAlmostEqual(sum(q),1.);self.assertGreaterEqual(min(q),0.)
    def test_exact_existing_hlsl_insert(self):
        from StudioHanamiArtOpenSubstrate import BLOCK
        q=extend_exact_current(HLSL)
        self.assertEqual(q.replace(BLOCK,''),HLSL)
        self.assertIn('MeadowN*MeadowW',q);self.assertIn('MeadowP.g*MeadowW',q);self.assertIn('MeadowP.r*MeadowW',q)
if __name__=='__main__':unittest.main()
