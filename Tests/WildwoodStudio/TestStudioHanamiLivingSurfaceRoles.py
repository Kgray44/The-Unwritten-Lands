import hashlib,pathlib,sys,unittest
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[2]/"Tools/Verdant/Studio"))
from StudioHanamiLivingSurfaceRoles import candidate,extend_exact_current,OLD
class Living(unittest.TestCase):
    # 0ddb actual native physical anchors. UV woodland and meadow below
    # are sensitivity probes, not claimed measured per-pixel habitat UV.
    forest=(.822,.014,.833,.212)
    bank=(.580,0.,.857,.480)
    raised=(.612,.322,.201,.615)
    slope=(.144,.697,.390,.805)
    offtrail=(.700,.231,.629,.478)
    # Normalized source test fixture, patterned on actual Forest 72% leaf.
    roles=(.034,.136,.723,0.,0.,.076,.015,.016)
    def check(self,site,wood,meadow,active,patch=1.):
        a=candidate(self.roles,meadow,wood,*site,patch,.4,.6,active)
        self.assertAlmostEqual(sum(a),1.)
        self.assertTrue(all(0<=v<=1 for v in a))
        return a
    def test_humid_site_sensitivity(self):
        for site in (self.forest,self.bank,self.offtrail):
            old=self.check(site,.75,0.,0.);new=self.check(site,.75,0.,1.)
            self.assertGreater(new[5],old[5])
            self.assertGreaterEqual(new[2],.48*old[2])
            self.assertEqual(new[4],old[4]); self.assertEqual(new[7],old[7])
    def test_dry_raised_and_exposed_slope_retained(self):
        for site in (self.raised,self.slope):
            self.assertEqual(self.check(site,.75,0.,0.),self.check(site,.75,0.,1.))
        self.assertEqual(self.check(self.forest,0.,0.,0.),self.check(self.forest,0.,0.,1.))
        self.assertEqual(self.check(self.forest,.75,0.,0.,0.),self.check(self.forest,.75,0.,1.,0.))
    def test_open_actual_grid_anchor_and_moderate_opportunity(self):
        # Actual native grid anchor -32,72: meadow 1, rock0,
        # moisture.934409, canopy.070566; exposure not logged, irrelevant here.
        site=(.070566,0.,.934409,.4)
        self.assertEqual(self.check(site,0.,1.,0.),self.check(site,0.,1.,1.))
        old=self.check(site,0.,.20,0.);new=self.check(site,0.,.20,1.)
        self.assertGreater(new[7],old[7]+.15)
        # Existing exposed rock hard gate still protects.
        rock=(.20,.90,.90,.80)
        self.assertEqual(self.check(rock,0.,.5,0.),self.check(rock,0.,.5,1.))
    def test_graph_surgical_and_debug(self):
        from StudioHanamiArtForestFloor import HLSL
        from StudioHanamiArtOpenSubstrate import extend_exact_current as previous
        from StudioHanamiPetalDepositUndercoatMaterial import apply
        # Reconstruct source-only exact graph, verify against actual prior
        # independent native donor HLSL digests (not a synthetic token stub).
        for code,expected in ((HLSL,"fded895251254e43f7f0419311ca12472feead1d395a14178004fb3d26c72385"),(apply(HLSL),"9e458ec661a2636db5a28b181b00d029ecd52165b759fc955082b4109331a73f")):
            raw=previous(code)
            self.assertEqual(hashlib.sha256(raw.encode()).hexdigest(),expected)
            edited=extend_exact_current(raw)
            self.assertIn(OLD,edited)
            self.assertNotIn("M1N",edited);self.assertNotIn("M2N",edited)
            self.assertIn("StudioLivingSurfaceRolesActive",edited)
            self.assertIn("return float3(SpringCoverW,MeadowW,GreenMossW);",edited)
            with self.assertRaises(AssertionError):extend_exact_current(edited)
if __name__=="__main__":unittest.main()
