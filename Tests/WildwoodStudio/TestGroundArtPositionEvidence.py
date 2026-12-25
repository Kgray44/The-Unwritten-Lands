import unittest
from GroundArtPositionEvidence import inspect_positions
class GroundArtPositionTests(unittest.TestCase):
    def test_actual_position_accounting_fixture(self):
        # synthetic parser fixture not actual native evidence
        records=[["/Game/Test/asset"+str(i)] for i in range(13)]
        receipt={"records":records}
        branch="STUDIO_GROUND_ACCENT_POSITION tile=-1,2 role=20 variant=1 id=123456789abcdef0 source=/Game/Test/asset1.asset1 group_id=100 index=0 xy_m=-4.0,34.0 heel_cm=-400,3400,18.0 floor_cm=-400,3400,20.0 embed_cm=2.0 error_cm=0.0 rooted=0 wpo=0 query=0 native=1 optical_motion=0\n"
        tuft="STUDIO_GROUND_ACCENT_POSITION tile=-1,2 role=21 variant=0 id=123456789abcdef1 source=/Game/Test/asset3.asset3 group_id=101 index=0 xy_m=-5.0,34.0 heel_cm=-500,3400,19.8 floor_cm=-500,3400,20.0 embed_cm=0.2 error_cm=0.0 rooted=1 wpo=1 query=0 native=1 optical_motion=0\n"
        tile="STUDIO_GROUND_ACCENT_TILE tile=-1,2 branch=1 tuft=1 broadleaf=0 admitted=2 rejected=2 pending_visual=1\n"
        raw=branch+tuft+tile
        out=inspect_positions(raw+raw,receipt)
        self.assertEqual(out["unique_positions"],2);self.assertEqual(out["actual_position_events"],4)
        self.assertEqual(out["selected_close_candidate_positions"][0]["count_within_3m"],2)
        self.assertEqual(out["rendered_motion_contact"],"NOT_RUN")
        foot="STUDIO_GROUND_ACCENT_CONTACT group_id=101 index=0 source=/Game/Test/asset3.asset3 sole_cm=-500,3400,20 rooted=1 proxy=1 root_inputs=1 optical_motion=0\n"
        self.assertEqual(inspect_positions(raw+foot,receipt)["actual_contact_proxy_events"],1)
        with self.assertRaises(ValueError):inspect_positions(raw+foot.replace("group_id=101","group_id=102"),receipt)
        with self.assertRaises(ValueError):inspect_positions(raw+foot.replace("root_inputs=1","root_inputs=0"),receipt)

        for x in (branch+tile,raw.replace("asset1.asset1","asset2.asset2"),raw.replace("rooted=0","rooted=1"),raw.replace("embed_cm=2.0","embed_cm=5.0"),raw.replace("xy_m=-4.0","xy_m=4.0"),raw.replace("query=0","query=1"),raw+raw.replace("xy_m=-4.0","xy_m=-3.9"),branch+branch+tuft+tile):
            with self.assertRaises(ValueError):inspect_positions(x,receipt)
if __name__=="__main__":unittest.main()
