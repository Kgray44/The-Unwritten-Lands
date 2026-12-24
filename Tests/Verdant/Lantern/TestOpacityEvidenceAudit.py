import base64
import unittest
from OpacityEvidenceAudit import audit_pair,reconcile_original_metrics

T=[0.,0.,0.,0.,0.,1.,0.,1.,0.,0.,0.,1.,0.,1.,0.]
# UV-small but physically larger source triangle, wholly in first texel.
S=[.01,.01,0.,0.,0.,.02,.01,2.,0.,0.,.01,.02,0.,2.,0.]
D=[0.,0.,0.,0.,0.,0.,0.,1.,0.,0.,0.,0.,0.,1.,0.]

def row(n,pixels,samples):
    return {"asset":"synthetic","material":"synthetic","resolution":n,"clip":.5,
            "opaque_pixels":sum(x>=128 for x in pixels),
            "mask_u8_base64":base64.b64encode(bytes(pixels)).decode(),
            "foliage_triangles":100,"exact_bark_triangles":20,"triangles_uv0_xyz":samples}

class PairAuditTest(unittest.TestCase):
    def test_resolution_dependent_refusal_cannot_improve_denominator(self):
        a=row(2,[255]*4,[T,S])
        b=row(8,[255 if (x+y)%2==0 else 0 for y in range(8) for x in range(8)],[T,S])
        r=audit_pair(a,b,budget=20)
        low,high=r["resolutions"]
        self.assertEqual(low["source_area_cm2"],2.5)
        self.assertEqual(high["source_area_cm2"],2.5)
        self.assertEqual(high["refused_source_area_cm2"],.5)
        self.assertEqual(high["accepted_source_area_cm2"],2.)
        self.assertEqual(high["refusals_by_reason"]["bounded fragmentation work exceeded"]["sample_indices"],[0])
        pair=r["paired"]
        self.assertEqual(pair["accepted_source_area_both_cm2"],2.)
        self.assertEqual(pair["unpaired_source_area_cm2"],.5)
        self.assertEqual(pair["absolute_delta"],0.)
        self.assertEqual(pair["only_low_accepted_indices"],[0])
        self.assertEqual(pair["low_fragments"],pair["high_fragments"])
        self.assertIsNone(r["projected_foliage_fragments"])
        self.assertEqual(r["status"],"PAIRED_NOT_FEASIBLE")

    def test_zero_refusals_and_retained_fraction(self):
        a=row(2,[255,0,255,0],[T])
        b=row(4,[255,255,0,0]*4,[T])
        r=audit_pair(a,b)
        self.assertTrue(r["zero_refusals_both"])
        self.assertEqual(r["resolutions"][1]["refused_source_area_cm2"],0.)
        self.assertEqual(r["resolutions"][1]["refusals_by_reason"],{})
        self.assertAlmostEqual(r["paired"]["low_retained_fraction"],.75)
        self.assertAlmostEqual(r["paired"]["high_retained_fraction"],.75)
        self.assertEqual(r["status"],"PAIRED_FEASIBLE_FOR_SINGLE_BRANCH_AUTHOR")

    def test_all_refused_no_false_zero_or_convergence(self):
        r=audit_pair(row(2,[255]*4,[D]),row(4,[255]*16,[D]))
        self.assertEqual(r["resolutions"][0]["refused_source_area_cm2"],.5)
        self.assertIsNone(r["paired"]["absolute_delta"])
        self.assertIsNone(r["resolutions"][0]["retained_fraction_on_accepted"])
        self.assertEqual(r["resolutions"][0]["full_source_retained_fraction_lower_bound"],0.)
        self.assertEqual(r["resolutions"][0]["full_source_retained_fraction_upper_bound"],1.)
        self.assertEqual(r["status"],"PAIRED_NOT_FEASIBLE")

    def test_genuinely_clear_is_zero_not_refused(self):
        r=audit_pair(row(2,[0]*4,[T]),row(4,[0]*16,[T]))
        self.assertEqual(r["resolutions"][0]["accepted_zero_retained_area_samples"],1)
        self.assertEqual(r["resolutions"][0]["accepted_zero_fragment_samples"],1)
        self.assertEqual(r["resolutions"][0]["refused_samples"],0)
        self.assertEqual(r["paired"]["low_retained_fraction"],0.)
        self.assertEqual(r["status"],"PAIRED_NOT_FEASIBLE")

    def test_replay_legacy_accepted_source_denominator(self):
        a=row(2,[255]*4,[T,S])
        b=row(8,[255 if (x+y)%2==0 else 0 for y in range(8) for x in range(8)],[T,S])
        result=audit_pair(a,b,budget=20)
        metrics=[]
        for x in result["resolutions"]:
            metrics.append({"resolution":x["resolution"],"sampled":x["samples"],"refused":x["refused_samples"],
                            "fragment_count":x["fragments_on_accepted"],"source_area_cm2":x["accepted_source_area_cm2"],
                            "retained_area_cm2":x["retained_area_on_accepted_cm2"],"retained_fraction":x["retained_fraction_on_accepted"]})
        reconcile_original_metrics(metrics,result)
        metrics[1]["source_area_cm2"]=2.5
        with self.assertRaises(ValueError):reconcile_original_metrics(metrics,result)

    def test_reordered_samples_or_changed_clip_rejected(self):
        with self.assertRaises(ValueError):
            audit_pair(row(2,[255]*4,[T,S]),row(4,[255]*16,[S,T]))
        a=row(2,[255]*4,[T]);b=row(4,[255]*16,[T]);b["clip"]=.4
        with self.assertRaises(ValueError):audit_pair(a,b)

if __name__=="__main__":unittest.main()
