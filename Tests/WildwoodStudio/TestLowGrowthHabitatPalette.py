from pathlib import Path
import sys,unittest
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/"Tools/WildwoodStudio"))
import LowGrowthHabitatPalette as P
import VegetationRegistry as V
def site(**kwargs):
    s=dict(context="woodland",substrate="acidic_organic",season="spring",water_kind="none",dry_contact=True,soil_moisture=.55,sunlight=.35,canopy=.6,slope=.1,disturbance=.2,soil_organic=.65,water_distance_m=30.)
    s.update(kwargs);return s
class Habitat(unittest.TestCase):
    def test_explicit_distinct_domains(self):
        self.assertTrue(P.support("Plant_Wood_Anemone",site())["habitat_candidate"])
        self.assertFalse(P.support("Plant_Bulrush",site())["habitat_candidate"])
        self.assertFalse(P.support("Shrub_Beach_Rose",site())["habitat_candidate"])
        self.assertFalse(P.support("Plant_Dandelion",site())["habitat_candidate"])
        self.assertTrue(P.support("Plant_Dandelion",site(context="open_meadow",sunlight=.8,canopy=.1,disturbance=.5))["habitat_candidate"])
        self.assertTrue(P.support("Plant_Bulrush",site(context="freshwater_margin",water_kind="freshwater",substrate="wet_mineral",soil_moisture=.9,canopy=.1,sunlight=.8,water_distance_m=.4))["habitat_candidate"])
        self.assertFalse(P.support("Plant_Bulrush",site(context="freshwater_margin",water_kind="freshwater",substrate="wet_mineral",soil_moisture=.9,canopy=.1,sunlight=.8,water_distance_m=.4,dry_contact=False))["habitat_candidate"])
        self.assertTrue(P.support("Shrub_Beach_Rose",site(context="coastal_dune",water_kind="marine",substrate="sand",soil_moisture=.35,canopy=.1,sunlight=.8,water_distance_m=15.))["habitat_candidate"])
    def test_unknown_fails_closed_and_proposals_unbound(self):
        self.assertFalse(P.support("Plant_Bilberry",site(substrate=None))["habitat_candidate"])
        self.assertFalse(P.support("Plant_Bilberry",dict())["habitat_candidate"])
        self.assertFalse(P.support("Plant_Bilberry",site(canopy=float("nan")))["habitat_candidate"])
        for k in P.POLICIES:
            p=P.registry_proposal(k);V.proposal(p);self.assertIsNone(p["role"])
            x=P.support(k,site());self.assertFalse(x["placement_authorized"]);self.assertFalse(x["ordinary_default"])
        self.assertIsNone(P.registry_proposal("Unknown"))
    def test_containment_and_no_water_root_handoff(self):
        x=site(context="freshwater_margin",water_kind="freshwater",substrate="wet_mineral",soil_moisture=.75,canopy=.2,sunlight=.8,disturbance=.8,water_distance_m=3.)
        self.assertFalse(P.support("Shrub_Japanese_Knotweed",x)["habitat_candidate"])
        x["explicit_contained_research"]=True
        self.assertTrue(P.support("Shrub_Japanese_Knotweed",x)["habitat_candidate"])
        self.assertFalse(P.support("Shrub_Japanese_Knotweed",x)["placement_authorized"])
    def test_variant_evidence_not_promoted(self):
        f={"primary_meshes":[{"object":"/Game/X.A","class_name":"SkeletalMesh","hard_graph":{"pristine":True}},{"object":"/Game/X.B","class_name":"SkeletalMesh"}],"representative_readbacks":[{"object":"/Game/X.A","class_name":"SkeletalMesh","bone_count":20,"reference_bounds_cm":{"dimensions":[1,2,3]},"native_motion":"NOT_RUN"}]}
        r=P.inventory_candidates({"actual_source_readback_only":True,"source_packages_unchanged":True,"selected_families":{"Plant_Wood_Anemone":f}})
        self.assertEqual(len(r),1);self.assertEqual(r[0]["actual_registry_variant_count"],2);self.assertEqual(r[0]["metadata_readback_count"],1)
        self.assertFalse(r[0]["integration_candidate"]);self.assertFalse(r[0]["qualified"]);self.assertFalse(r[0]["preview"])
        self.assertEqual(r[0]["actual_representatives"][0]["bone_count"],20)
        f["representative_readbacks"][0]["object"]="/Game/X.C"
        with self.assertRaises(ValueError):P.inventory_candidates({"source_packages_unchanged":True,"selected_families":{"Plant_Wood_Anemone":f}})
if __name__=="__main__":unittest.main()
