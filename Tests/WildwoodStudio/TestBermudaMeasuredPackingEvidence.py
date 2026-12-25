"""Synthetic counter parser checks, NOT native coverage evidence."""
import unittest
from BermudaMeasuredPackingEvidence import inspect


def fixture(measured=False):
    mode=int(measured)
    return (f"STUDIO_BERMUDA_PACKING measured_variants={mode} original_heel_clearance_m=.025 root_radius_m=.004 root_residual_m=.008 far_replacement=0 gameplay_authority=0\n"
            "STUDIO_BERMUDA_CLEARANCE tile=2,-3 lane=1 missing_grass_parent=4 physical=2 other_plant=3 grass_heel=1 interleave_candidates=7 no_owner_mutation=1\n"
            f"STUDIO_BERMUDA_BLOCK_ROLE tile=2,-3 measured_variants={mode} role=5 variant=4 physical=0 other={0 if measured else 3} heel=1 eligible_touch=8 extended_touch=9 legacy_extended_block={0 if measured else 3} touch_is_candidate_total=0 no_owner_mutation=1\n"
            f"STUDIO_BERMUDA_BLOCK_ROLE tile=2,-3 measured_variants={mode} role=4 variant=2 physical=2 other={3 if measured else 0} heel=0 eligible_touch=0 extended_touch=0 legacy_extended_block=0 touch_is_candidate_total=0 no_owner_mutation=1")


class PackingEvidence(unittest.TestCase):
    def test_baseline(self):
        result=inspect(fixture(),False)
        self.assertEqual(result["first_block_extended_grass"],3)
        self.assertFalse(result["actual_density_measured"])

    def test_opt_in(self):
        result=inspect(fixture(True),True)
        self.assertEqual(result["first_block_extended_grass"],0)

    def test_aggregate_mismatch(self):
        with self.assertRaises(ValueError):inspect(fixture().replace("physical=2 other_plant","physical=1 other_plant"),False)

    def test_false_non_grass_heel(self):
        with self.assertRaises(ValueError):inspect(fixture().replace("role=5 variant=4","role=4 variant=4"),False)

    def test_opt_in_cannot_legacy_block(self):
        with self.assertRaises(ValueError):inspect(fixture(True).replace("legacy_extended_block=0","legacy_extended_block=1"),True)

    def test_wrong_scope(self):
        with self.assertRaises(ValueError):inspect(fixture(),True)

if __name__=="__main__":unittest.main()
