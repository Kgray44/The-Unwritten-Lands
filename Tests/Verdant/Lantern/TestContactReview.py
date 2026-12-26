import unittest
from ContactReview import report
class ContactReviewTest(unittest.TestCase):
    def test_native_radius_and_height_delta_not_collider(self):
        data={'assets':[{'role':'Spruce','package':'real/source','bounds_cm':[100,100,2500],'radial_samples':[{'height_cm':100,'vertices':40,'p10_radius_cm':15,'median_radius_cm':22}]}]}
        r=report(data);self.assertAlmostEqual(r['canonical_radius_range_cm'][0],14.4);self.assertAlmostEqual(r['assets'][0]['default_median_minus_canonical_proxy_cm'][0],5.04);self.assertIn('SCREENING ONLY',r['assets'][0]['status'])
    def test_missing_samples_report_not_pass(self):
        self.assertEqual(report({'assets':[{'role':'Alder','package':'real/source'}]})['assets'][0]['status'],'UNMEASURED')
if __name__=='__main__':unittest.main()
