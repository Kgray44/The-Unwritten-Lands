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
        for malformed in (pair+"\n"+pair,pair.replace("rooted=1","rooted=0"),pair.replace("count=4","count=3"),
                          pair.replace("collision=0","collision=1"),pair.replace("budget=72","budget=73"),
                          pair.replace("ground_rejected=1","ground_rejected=0"),pair+"\nLANTERN_COVER_GAP tile=1,0",
                          log.replace("remaining=0","remaining=1"),log.replace("pose=12345678","pose=11111111",1)):
            with self.assertRaises(ValueError):C.inspect_coverage(malformed)
    def test_region_mix_does_not_hide_monoculture(self):
        path=lambda s:f"/Game/Megaplant_Library/Tree_{s}/Tree_{s}_01/Tree_{s}_01_A.Tree_{s}_01_A"
        rows=[f"LANTERN_REGION role=form101 asset={path('Norway_Spruce')} cell=0,0 count=10",
              f"LANTERN_REGION role=form102 asset={path('European_Aspen')} cell=0,0 count=4",
              f"LANTERN_REGION role=form101 asset={path('Norway_Spruce')} cell=-1,0 count=9"]
        r=C.mature_region_mix("\n".join(rows))
        self.assertEqual((r["mixed"],r["conifer_only"],r["broadleaf_only"]),(1,1,0))
if __name__=="__main__":unittest.main()
