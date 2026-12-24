import unittest
from ArtEvidence import source,inspect_art
CROWNS='\n'.join('STUDIO_CROWN_SOURCE role=%d variant=%d source=%s.%s width_m=5.000 depth_m=5.000 height_m=10.000 mean_footprint_m=5.000'%(r,v,source(r,v),source(r,v).rsplit('/',1)[-1]) for r in (0,1) for v in range(3))+'\n'
TREE='STUDIO_ART_BATCH tile=-1,2 role=0 variant=1 source='+source(0,1)+' count=2 interaction=2\nSTUDIO_ART_TILE tile=-1,2 instances=2 assemblies=1 tree_collision=2 physical_scans=0 fallback_scan_collision=0 rooted=0 pose=abcd ids=1234 max_seat_delta_cm=0.500\nSTUDIO_ART tile=-1,2 canopy=1 placements=2 assemblies=1\n'
FERN='STUDIO_ART_BATCH tile=-1,2 role=4 variant=1 source='+source(4,1)+' count=6 interaction=1\nSTUDIO_ART_TILE tile=-1,2 instances=6 assemblies=1 tree_collision=0 physical_scans=0 fallback_scan_collision=0 rooted=6 pose=ef12 ids=4567 max_seat_delta_cm=0.200\nSTUDIO_ART tile=-1,2 canopy=0 placements=6 assemblies=1\n'
class TestArtEvidence(unittest.TestCase):
    def test_readback_reentry(self):
        r=inspect_art(CROWNS+TREE+FERN+TREE);self.assertEqual(r['unique_roles'],{'Spruce':2,'Fern':6});self.assertEqual(r['repeat_visits'],1);self.assertEqual(r['native_contact_counts']['rooted'],6);self.assertFalse(r['release_eligible'])
    def test_reject_false_source_collision_seat_and_receipt(self):
        for t in (CROWNS+TREE.replace('interaction=2','interaction=0'),CROWNS+TREE.replace('tree_collision=2','tree_collision=1'),CROWNS+FERN.replace('max_seat_delta_cm=0.200','max_seat_delta_cm=60.100'),CROWNS+TREE+TREE.replace('ids=1234','ids=abcd'),CROWNS+FERN.replace('canopy=0','canopy=1'),CROWNS+TREE.replace(source(0,1),source(0,2)),CROWNS+TREE.split('STUDIO_ART tile')[0],TREE):
            with self.assertRaises(ValueError):inspect_art(t)
if __name__=='__main__':unittest.main()
