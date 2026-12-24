from pathlib import Path
import unittest
from CoverageEvidence import inspect_relief
ROOT=Path(__file__).resolve().parents[3]
BASE='LANTERN_RELIEF_BATCH tile=1,2 role=2 source=/Game/Foundry/Scans/Stone/SM_xlnkecr_tier_2/StaticMeshes/SM_xlnkecr_tier_2.SM_xlnkecr_tier_2 material=/Game/Foundry/Scans/Stone/SM_xlnkecr_tier_2/Materials/MI_xlnkecr.MI_xlnkecr count=4 pose=abcd collision=0 rooted=0\nLANTERN_RELIEF_TILE tile=1,2 offers=8 added=4 budget=36\nLANTERN_RELIEF_RETIRE tile=1,2 batches=1 remaining=0\n'
class TestFloorRelief(unittest.TestCase):
    def test_actual_receipt_and_repeat(self):
        self.assertEqual(inspect_relief(BASE*2)['unique_roles'],{'Stone':4})
        self.assertEqual(inspect_relief(BASE*2)['resident_tiles_at_log_end'],0)
    def test_fail_closed(self):
        for s in (BASE.replace('collision=0','collision=1'),BASE.replace('rooted=0','rooted=1'),BASE.replace('count=4','count=13'),BASE.replace('Scans/Stone','Scans/Cliff'),BASE.replace('remaining=0','remaining=1'),BASE+BASE.replace('pose=abcd','pose=dead'),BASE+'LANTERN_RELIEF_GAP tile=1,2'):
            with self.assertRaises(ValueError):inspect_relief(s)
    def test_source_route(self):
        s=(ROOT/'Source/UnwrittenLands/Meadow.cpp').read_text().split('// Independent low-profile 3D scan layer.',1)[1].split('void AIsland::AddMeadowTile',1)[0]
        for token in ('FR::TileBudget','FR::Limit','Kind::Roots','Kind::Log','Kind::Stone','Kind::Moss','CoverVariant','BT::RootFree','BT::Lane','CanonicalHeels.Find','LiveHeels.Find','ReliefHeels.Find','Shape.EdgeGap','FR::SeatToleranceCm','NoCollision','GroundContactRooted','StaticSourceMaterialsMatch','GetInstanceTransform','LANTERN_RELIEF_BATCH'):
            self.assertIn(token,s)
        self.assertNotIn('CanonicalPlants.Add',s)
        self.assertNotIn('SetRelativeScale3D',s)
if __name__=='__main__':unittest.main()
