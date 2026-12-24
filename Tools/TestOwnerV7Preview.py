import unittest
from pathlib import Path
from unittest.mock import patch
import LanternPrivate as L
class PreviewPolicy(unittest.TestCase):
    def test_only_explicit_owner_preview_can_cook_upland(self):
        ticket=dict(ground_organic_upland=True,ground_sm5_sampler=True,aspen_trial=True,receipt_sha256="b"*64)
        job=dict(lantern_private=ticket,lantern_test_preview=True,owner_v7_roster_preview=True)
        with patch("OrganicFloorAdmission.preview_receipt_sha",return_value="b"*64):
            self.assertEqual(len(L.cook_args(job,Path("test"))),1)
        for k in ("lantern_test_preview","owner_v7_roster_preview"):
            with self.assertRaises(RuntimeError):L.cook_args(dict(job,**{k:False}),Path("test"))
        with patch("OrganicFloorAdmission.preview_receipt_sha",return_value="b"*64):
            for invalid in (dict(ticket,receipt_sha256="a"*64),dict(ticket,ground_sm5_sampler=False),dict(ticket,aspen_trial=False),dict(ticket,native_alder_trial=True)):
                with self.assertRaises(RuntimeError):L.cook_args(dict(job,lantern_private=invalid),Path("test"))
if __name__=="__main__":unittest.main()
