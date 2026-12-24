import unittest
import CoverageEvidence as C

def batch(k="0,0",role=0,count=4,pose="12345678",collision=0,rooted=1):
    src,mat=C.ROLES[role]
    return f"LANTERN_COVER_BATCH tile={k} role={role} source=/Game/Foundry/Scans/{src}/source.mesh material=/Game/Foundry/RuntimeFoliage/LivingGround/{mat}.{mat} count={count} pose={pose} collision={collision} rooted={rooted}"
def tile(k="0,0",canonical=0,offers=7,added=4,roots=1,rocks=1,ground=1):
    return f"LANTERN_COVER_TILE tile={k} canonical={canonical} offers={offers} added={added} budget=72 root_or_lane={roots} rock_or_grass={rocks} ground_rejected={ground}"
class CoverageEvidence(unittest.TestCase):
    def test_independent_reentry_and_bare_coverage(self):
        pair=batch()+"\n"+tile()
        log=pair+"\nLANTERN_COVER_RETIRE tile=0,0 batches=1 remaining=0\n"+pair
        r=C.inspect_coverage(log)
        self.assertEqual((r["unique_tiles"],r["retired"],r["restored"],r["counts"]["filled_bare_tiles"]),(1,1,1,1))
        self.assertFalse(r["release_eligible"])
        self.assertEqual((r["counts"]["added"],r["total_instance_admissions"],r["repeated_instance_admissions"],r["tile_visits"],r["repeated_tile_visits"]),(4,8,4,2,1))
        for malformed in (pair+"\n"+pair,pair.replace("rooted=1","rooted=0"),pair.replace("count=4","count=3"),
                          pair.replace("collision=0","collision=1"),pair.replace("budget=72","budget=73"),
                          pair.replace("ground_rejected=1","ground_rejected=0"),pair+"\nLANTERN_COVER_GAP tile=1,0",
                          log.replace("remaining=0","remaining=1"),log.replace("pose=12345678","pose=11111111",1)):
            with self.assertRaises(ValueError):C.inspect_coverage(malformed)
    def test_ecology_variants_and_static_moss_are_accounted(self):
        g0=batch(count=2).replace("role=0 source=","role=0 variant=0 source=")
        g1=g0.replace("variant=0","variant=1").replace("source.mesh","other.mesh").replace("count=2","count=1")
        fern=batch(role=1,count=2).replace("role=1 source=","role=1 variant=0 source=")
        moss="LANTERN_COVER_BATCH tile=0,0 role=3 variant=0 source=/Game/Foundry/Scans/Moss/rock_moss_set_01_2k/StaticMeshes/rock_moss_set_01_rock01.rock_moss_set_01_rock01 material=/Game/Foundry/Scans/Moss/rock_moss_set_01_2k/Materials/rock_moss_set_01.rock_moss_set_01 count=1 pose=abcd9876 collision=0 rooted=0"
        summary=tile(offers=9,added=6)+" attempts=13 retry_added=2 root_attempts=3 rock_attempts=3 ground_attempts=1"
        pair="\n".join((g0,g1,fern,moss,summary))
        log=pair+"\nLANTERN_COVER_RETIRE tile=0,0 batches=4 remaining=0\n"+pair
        r=C.inspect_coverage(log)
        self.assertEqual((r["counts"]["Grass"],r["counts"]["Fern"],r["counts"]["Moss"],r["counts"]["retry_added"]),(3,2,1,2))
        self.assertEqual((r["resident_tile_peak"],r["resident_instance_peak"],r["resident_batch_peak"],r["restored"]),(1,6,4,1))
        for invalid in (pair.replace("variant=1","variant=0"),pair.replace("other.mesh","source.mesh"),
            pair.replace(moss,moss.replace("rooted=0","rooted=1")),pair.replace(moss,moss.replace("variant=0 ","")),
            pair.replace("attempts=13","attempts=28"),pair.replace("retry_added=2","retry_added=7"),
            pair.replace("ground_attempts=1","ground_attempts=0"),pair.replace("collision=0 rooted=0","collision=1 rooted=0")):
            with self.assertRaises(ValueError):C.inspect_coverage(invalid)
    def test_core_fringe_actual_source_receipt(self):
        g0=batch(count=2).replace("role=0 source=","role=0 variant=0 source=").replace("source.mesh","grass_medium_01_tall_a_LOD0.grass_medium_01_tall_a_LOD0")
        g1=batch(count=1).replace("role=0 source=","role=0 variant=1 source=").replace("source.mesh","grass_medium_01_tiny_b_LOD0.grass_medium_01_tiny_b_LOD0")
        fern=batch(role=1,count=2).replace("role=1 source=","role=1 variant=0 source=").replace("source.mesh","fern_02_b.fern_02_b")
        summary=tile(offers=9,added=5,roots=2,rocks=1,ground=1)+" attempts=13 retry_added=2 root_attempts=4 rock_attempts=3 ground_attempts=1 core_offers=4 dominant_core=1 core_accepted=4 fringe_accepted=1"
        pair="\n".join((g0,g1,fern,summary));r=C.inspect_coverage(pair)
        self.assertEqual((r["counts"]["core_grass_fern"],r["counts"]["fringe_grass_fern"],r["counts"]["core_offers"]),(4,1,4))
        for invalid in (pair.replace("fern_02_b","fern_02_d"),pair.replace("tiny_b","tall_b"),pair.replace("tall_a","tiny_a"),pair.replace("dominant_core=1","dominant_core=0"),pair.replace("core_accepted=4","core_accepted=3"),pair.replace("core_offers=4","core_offers=10")):
            with self.assertRaises(ValueError):C.inspect_coverage(invalid)
    def test_matched_route_counts_are_not_visual_release(self):
        route="LANTERN_ROUTE command=LanternSiteGround ok=1\n"
        baseline=route+batch()+"\n"+tile()
        candidate=route+batch(count=5)+"\n"+tile(added=5,offers=8)
        r=C.compare_routes(baseline,candidate)
        self.assertEqual((r["matched_unique_cells"],r["matched_baseline"]["instances"],r["matched_candidate"]["instances"]),(1,4,5))
        self.assertFalse(r["release_eligible"])
        self.assertTrue(r["visual_review_required"])
        for changed in (candidate.replace("command=LanternSiteGround","command=LanternSiteBend"),candidate.replace("canonical=0","canonical=1"),candidate.replace("ok=1","ok=0")):
            with self.assertRaises(ValueError):C.compare_routes(baseline,changed)
    @staticmethod
    def roster(rows):
        return "\n".join(
            f"LANTERN_MIXED_MATURE form={f} native_source={a} count={n}\n"
            f"LANTERN_REGION role=form{f} asset={a} cell={k} count={n}"
            for f,a,k,n in rows)
    def test_region_mix_does_not_hide_monoculture(self):
        spruce=C.mature_path("Norway_Spruce","A"); aspen=C.mature_path("European_Aspen","B")
        rows=[(101,spruce,"0,0",10),(202,aspen,"0,0",4),(101,spruce,"-1,0",9)]
        r=C.mature_region_mix(self.roster(rows))
        self.assertEqual((r["mixed"],r["conifer_only"],r["broadleaf_only"]),(1,1,0))
        self.assertTrue(r["complete"]); self.assertEqual(r["native_mature_total"],23)
    def test_future_hornbeam_requires_exact_admission(self):
        spruce=C.mature_path("Norway_Spruce","A")
        hornbeam="/Game/EuropeanHornbeam/Geometry/PivotPainter/SM_EuropeanHornbeam_Forest_03_PP.SM_EuropeanHornbeam_Forest_03_PP"
        rows=[(101,spruce,"0,0",10),(202,hornbeam,"0,0",4)]
        raw=self.roster(rows)
        r=C.mature_region_mix(raw)
        self.assertEqual((r["mixed"],r["unknown_count"],r["native_mature_total"]),(0,4,14))
        self.assertTrue(r["reconciled"]); self.assertFalse(r["complete"])
        admitted={hornbeam:("broadleaf",{202,203})}
        r=C.mature_region_mix(raw,admitted)
        self.assertTrue(r["complete"]);self.assertEqual((r["mixed"],r["unknown_count"]),(1,0))
        wrong=self.roster([(101,hornbeam,"0,0",4)])
        self.assertFalse(C.mature_region_mix(wrong,admitted)["complete"])
        with self.assertRaises(ValueError):C.mature_region_mix(raw,{hornbeam:("broadleaf",{101})})
    def test_region_counts_reconcile_exact_source(self):
        s=C.mature_path("Norway_Spruce","A")
        raw=self.roster([(101,s,"0,0",10)])
        r=C.mature_region_mix(raw.replace("cell=0,0 count=10","cell=0,0 count=9"))
        self.assertFalse(r["complete"]);self.assertEqual(r["unmatched"][0]["regional"],9)
        with self.assertRaises(ValueError):C.mature_region_mix(raw.splitlines()[1])
    def test_unknown_form_and_wrong_species_are_not_dropped(self):
        s=C.mature_path("Norway_Spruce","A");a=C.mature_path("European_Aspen","B")
        r=C.mature_region_mix(self.roster([(999,s,"0,0",2),(101,a,"1,0",3)]))
        self.assertFalse(r["complete"]);self.assertEqual(r["unknown_count"],5)
if __name__=="__main__":unittest.main()
