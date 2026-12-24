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
    def test_spatial_midstory_exact_receipt(self):
        far=TREE.replace('STUDIO_ART_TILE','STUDIO_ART_BATCH tile=-1,2 role=2 variant=0 source='+source(2,0)+' count=1 interaction=2\nSTUDIO_ART_TILE').replace('instances=2','instances=3').replace('tree_collision=2','tree_collision=3').replace('STUDIO_ART tile','STUDIO_SPATIAL_MIDSTORY tile=-1,2 mature=2 sapling=1 shrub=0\nSTUDIO_ART tile').replace('placements=2','placements=3')
        out=inspect_art(CROWNS+far+FERN+far,spatial_layers=True)
        self.assertEqual(out['unique_roles'],{'Spruce':2,'SpruceYoung':1,'Fern':6})
        self.assertEqual(out['repeat_visits'],1)
        for invalid in (far.replace('sapling=1','sapling=0'),far.replace('tile=-1,2 mature','tile=-2,2 mature'),far.replace('STUDIO_SPATIAL_MIDSTORY','UNRELATED')):
            with self.assertRaises(ValueError):inspect_art(CROWNS+invalid,spatial_layers=True)
        with self.assertRaises(ValueError):inspect_art(CROWNS+far)
    def test_geology_native_role_and_contact_admission(self):
        rock='STUDIO_ART_BATCH tile=-1,2 role=7 variant=1 source='+source(7,1)+' count=2 interaction=3\n'
        far=TREE.replace('STUDIO_ART_TILE',rock+'STUDIO_ART_TILE').replace('instances=2','instances=4').replace('physical_scans=0','physical_scans=2').replace('placements=2','placements=4')
        far=far.replace('STUDIO_ART tile','STUDIO_SPATIAL_MIDSTORY tile=-1,2 mature=2 sapling=0 shrub=0\nSTUDIO_GEOLOGY_ROLE tile=-1,2 canopy=1 group=bedrock role=7 variant=1 contact=3 count=2\nSTUDIO_GEOLOGY_TILE tile=-1,2 structural=2 scree=0 cliff=0 moss_rock=2 shoulders=1 outcrops=0 steep_outcrops=0 burial_max_m=0.5 scree_requested=0 scree_budget_rejected=0\nSTUDIO_GEOLOGY_ADMISSION tile=-1,2 sampled=20 habitat=12 roll_rejected=4 fit_rejected=3 clearance_rejected=1\nSTUDIO_ART tile')
        chip='STUDIO_ART_BATCH tile=-1,2 role=8 variant=0 source='+source(8,0)+' count=5 interaction=0\n'
        near=FERN.replace('STUDIO_ART_TILE',chip+'STUDIO_ART_TILE').replace('instances=6','instances=11').replace('placements=6','placements=11')
        near=near.replace('STUDIO_ART tile','STUDIO_GEOLOGY_ROLE tile=-1,2 canopy=0 group=scree role=8 variant=0 contact=0 count=3\nSTUDIO_GEOLOGY_TILE tile=-1,2 structural=0 scree=3 cliff=0 moss_rock=0 shoulders=0 outcrops=0 steep_outcrops=0 burial_max_m=0.25 scree_requested=4 scree_budget_rejected=1\nSTUDIO_ART tile')
        out=inspect_art(CROWNS+far+near+far,spatial_layers=True,geology_layers=True)
        self.assertEqual(out["actual_geology"]["structural"],2)
        self.assertEqual(out["actual_geology"]["scree"],3)
        self.assertEqual(out["repeat_visits"],1)
        for invalid in (
            far.replace('group=bedrock role=7','group=bedrock role=8'),
            far.replace('contact=3 count=2','contact=0 count=2'),
            far.replace('moss_rock=2','moss_rock=1'),
            far.replace('habitat=12','habitat=21'),
            far.replace('STUDIO_GEOLOGY_ADMISSION','UNRELATED'),
            far.replace('STUDIO_GEOLOGY_ROLE','UNRELATED'),
            far.replace('STUDIO_GEOLOGY_TILE','UNRELATED'),
            near.replace('count=3\nSTUDIO_GEOLOGY_TILE','count=6\nSTUDIO_GEOLOGY_TILE'),
            near.replace('scree_budget_rejected=1','scree_budget_rejected=0'),
            near.replace('group=scree role=8','group=bedrock role=8')):
            with self.assertRaises(ValueError):inspect_art(CROWNS+invalid,spatial_layers=True,geology_layers=True)
        with self.assertRaises(ValueError):inspect_art(CROWNS+far,spatial_layers=True)
    def test_geology_zero_admission_empty_far_receipt(self):
        far=TREE.replace('STUDIO_ART tile','STUDIO_SPATIAL_MIDSTORY tile=-1,2 mature=2 sapling=0 shrub=0\nSTUDIO_GEOLOGY_ADMISSION tile=-1,2 sampled=0 habitat=0 roll_rejected=0 fit_rejected=0 clearance_rejected=0\nSTUDIO_ART tile')
        out=inspect_art(CROWNS+far,spatial_layers=True,geology_layers=True)
        self.assertEqual(out["actual_geology"]["structural"],0)
        self.assertEqual(out["actual_geology"]["far_admissions"],1)
        self.assertEqual(out["actual_geology"]["sampled"],0)
        for invalid in (far.replace('STUDIO_GEOLOGY_ADMISSION','MISSING'),far.replace('habitat=0','habitat=1')):
            with self.assertRaises(ValueError):inspect_art(CROWNS+invalid,spatial_layers=True,geology_layers=True)
if __name__=='__main__':unittest.main()
