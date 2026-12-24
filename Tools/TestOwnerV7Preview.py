import unittest
from pathlib import Path
import LanternPrivate as L
class PreviewPolicy(unittest.TestCase):
    def test_only_explicit_owner_preview_can_cook_upland(self):
        ticket=dict(ground_organic_upland=True,aspen_trial=True,receipt_sha256="a49cd0b2792fa4477eea9f4c1d99d3f8fec489c6b566d6bece3697ac70c8061d")
        job=dict(lantern_private=ticket,lantern_test_preview=True,owner_v7_roster_preview=True)
        self.assertEqual(len(L.cook_args(job,Path("test"))),1)
        for k in ("lantern_test_preview","owner_v7_roster_preview"):
            with self.assertRaises(RuntimeError):L.cook_args(dict(job,**{k:False}),Path("test"))
        for invalid in (dict(ticket,receipt_sha256="a"*64),dict(ticket,aspen_trial=False),dict(ticket,native_alder_trial=True)):
            with self.assertRaises(RuntimeError):L.cook_args(dict(job,lantern_private=invalid),Path("test"))
if __name__=="__main__":unittest.main()
