"""Synthetic parser-unit tests only; do not establish native gameplay evidence."""
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from Compare import inspect,route,save_snapshot
COMMON='''VALLEY_GENESIS recipe=8 digest=845b1ddb nodes=66049 generation_ms=0.5
VALLEY_MESH points=66049 faces=131072 fields=66049 sampled=66049 stream=80 rate=0.525000
VALLEY_READY recipe=8 available=1 producer=54530107 digest=845b1ddb
WILDWOOD_FOREST digest=845b1ddb trees=2 bodies=2 outside=2 groups=2 ids=abcdef0123456789
WILDWOOD_CANOPY parents=2 snapshot=abcdef01 bytes=100
VERDANT_ARRIVAL placed=1 fallback=0
'''
CANONICAL='LANTERN_REGION role=canonical_form101 asset=/Game/UnwrittenLands/fir cell=0,0 count=1\nLANTERN_REGION role=canonical_form202 asset=/Game/UnwrittenLands/alder cell=1,1 count=1\n'
NAMES=('Spawn','Ground','Dense','Edge','Clearing','Bend','Bank','Rock','RockLow','RockHigh','High','Offtrail')
ROCKS="LANTERN_ROCK_CONTACT name=RockLow item=3 low=0.0,0.0,10.0 high=1.0,0.0,20.0 hit=0.2,0.3,0.4 normal=0.0,0.0,1.0\nLANTERN_ROCK_CONTACT name=RockHigh item=3 low=0.0,0.0,10.0 high=1.0,0.0,20.0 hit=0.2,0.3,0.4 normal=0.0,0.0,1.0\n"
def sites(twin):return ''.join(f'LANTERN_SITE name={n} twin={int(twin)} xyz=0.000,0.000,10.000 camera=0.000,-23.000 FOV=90.000\n' for n in NAMES)
MOTION='''LANTERN_MOTION phase=Start xyz=0.0,0.0,10.0 speed=0 yaw=-23
LANTERN_MOTION phase=Walk xyz=250.0,0.0,10.0 speed=200 yaw=-23
LANTERN_MOTION phase=Run xyz=750.0,0.0,10.0 speed=400 yaw=-23
LANTERN_MOTION phase=Look xyz=800.0,0.0,10.0 speed=0 yaw=22
'''
ART='''LANTERN_STEM_VISUALS count=2
LANTERN_STEM_ATTEST members=2 skinned=1 rejected_wrong_form=2 rejected_wrong_root=2
LANTERN_TREE_WITNESS kind=native asset=/Game/Megaplant_Library/Tree_Norway_Spruce/Tree_Norway_Spruce_01/Tree_Norway_Spruce_01_A.Tree_Norway_Spruce_01_A root=0.000,0.000,0.000 ground=0.000 scale=1.00000 height_m=28.8454 provider=DynamicWindData
LANTERN_TREE_WITNESS kind=giant asset=/Game/Megaplant_Library/Tree_Norway_Spruce/Tree_Norway_Spruce_01/Tree_Norway_Spruce_01_A.Tree_Norway_Spruce_01_A root=1.000,0.000,0.000 ground=0.000 scale=1.12670 height_m=32.5000 provider=DynamicWindData
LANTERN_WIND_PROVIDER mature_spruce=2 gpu_only=1
LANTERN_WIND state=calm speed=0.00000 amplitude=0.00000 camera=1,2,3,4,5
LANTERN_WIND state=breeze speed=6.32000 amplitude=1.00000 camera=1,2,3,4,5
LANTERN_HIGHWOOD tops=1 base=2 mean_m=32.5000 max_m=32.5000
LANTERN_HEIGHT form=101 count=1 mean_m=32.5000 max_m=32.5000
LANTERN_NATIVE_HEIGHT form=202 count=1 scale=1 min_m=20.9000 mean_m=20.9000 max_m=20.9000
LANTERN_REGION role=form101 asset=/Game/Megaplant_Library/spruce cell=0,0 count=1
LANTERN_REGION role=form202 asset=/Game/BlackAlder/alder cell=1,1 count=1
LANTERN_FLOOR scan=wjvpaff cliff=xibjbg3
LANTERN_DRAW form=101 mesh=/Game/Megaplant_Library/spruce count=1
LANTERN_DRAW form=202 mesh=/Game/BlackAlder/alder count=1
LANTERN_ROOT mesh=/Game/Foundry/Scans/Roots/a count=1
LANTERN_LEGACY landscape=Fungi count=7
'''+''.join(f'LANTERN_REGION role=test asset=/Game/Foundry/Scans/{r}/scan cell={x},{y} count=1\n' for x,r in enumerate(('Grass','Fern','Flower','Moss')) for y in range(4))
class ParserTests(unittest.TestCase):
    def setUp(self):
        self.temp=TemporaryDirectory(); self.root=Path(self.temp.name); self.c=self.root/'c.log';self.t=self.root/'t.log'
        self.control=COMMON+CANONICAL+ROCKS+sites(False)+MOTION
        self.twin='LANTERN_ROUTE command=LanternTwin ok=1\n'+COMMON+CANONICAL+ART+ROCKS+sites(True)+MOTION+'LANTERN_ROUTE command=LanternOpen ok=1\nLANTERN_ROUTE command=LanternReturn ok=1\nLANTERN_ROUTE command=LanternLeave ok=1\nLANTERN_ROUTE command=LanternTwin ok=1\n'+COMMON+CANONICAL+ART+sites(True).splitlines()[0]+'\n'
        self.c.write_text(self.control);self.t.write_text(self.twin)
    def tearDown(self): self.temp.cleanup()
    def test_native_parser_accepts_only_complete_shapes(self):
        receipt=inspect(self.c,self.t);self.assertEqual(receipt['reentry'],'PASS');self.assertEqual(receipt['unsupported_legacy_roles'],{'landscape=Fungi':7});self.assertEqual(len(receipt['regions']),16);self.assertEqual(receipt['exact_physical_art_region_cells'],2)
    def test_reentry_terrain_mismatch(self):
        a,b=self.twin.split('LANTERN_ROUTE command=LanternLeave ok=1',1);self.t.write_text(a+'LANTERN_ROUTE command=LanternLeave ok=1'+b.replace('845b1ddb','cdc194a5'))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_missing_stem_visual_identity_rejected(self):
        self.t.write_text(self.twin.replace('rejected_wrong_root=2','rejected_wrong_root=1'))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_missing_supported_art_rejected(self):
        self.t.write_text(self.twin.replace(ART,ART+'LANTERN_GAP physical rock aspect count=1\n'))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_missing_one_physical_cell_rejected(self):
        self.t.write_text(self.twin.replace('LANTERN_REGION role=form202 asset=/Game/BlackAlder/alder cell=1,1 count=1\n',''))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_countless_gap_rejected(self):
        self.t.write_text(self.twin.replace('LANTERN_DRAW form=101','LANTERN_GAP meadow tile=2,3\nLANTERN_DRAW form=101',1))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_reentry_missing_art_rejected(self):
        a,b=self.twin.split('LANTERN_ROUTE command=LanternLeave ok=1',1);self.t.write_text(a+'LANTERN_ROUTE command=LanternLeave ok=1'+b.replace('LANTERN_REGION role=form202 asset=/Game/BlackAlder/alder cell=1,1 count=1\n',''))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_required_root_rejected(self):
        self.t.write_text(self.twin.replace('LANTERN_ROOT mesh=/Game/Foundry/Scans/Roots/a count=1\n',''))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_highwood_override_required(self):
        self.t.write_text(self.twin.replace('mean_m=32.5000','mean_m=14.7500'))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_authored_native_scale_required(self):
        self.t.write_text(self.twin.replace('scale=1 min_m','scale=0.7 min_m'))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_wind_provider_witness_required(self):
        self.t.write_text(self.twin.replace('amplitude=1.00000','amplitude=0.00000'))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_authored_model_height_must_match_actual_assembly(self):
        self.t.write_text(self.twin.replace('height_m=28.8454','height_m=26.8440'))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_unmatched_camera_rejected(self):
        self.t.write_text(self.twin.replace('camera=0.000,-23.000','camera=0.000,-24.000',1))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_actual_movement_required(self):
        self.t.write_text(self.twin.replace('speed=400 yaw=-23','speed=0 yaw=-23'))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_save_snapshot_checks_bytes(self):
        p=self.root/'Saved'/'SaveGames'/'Probe_a.sav';p.parent.mkdir(parents=True);p.write_bytes(b'GVAS control');a=save_snapshot(self.root);p.write_bytes(b'GVAS modified');self.assertNotEqual(a,save_snapshot(self.root))
    def test_commands_have_no_twin_save(self):
        self.assertIn('960:Input.+key K',route(False));self.assertNotIn('Input.+key K',route(True));self.assertIn('LanternReturn',route(True));self.assertEqual(route(True).count('Genesis.BookRoute LanternTwin'),2)
if __name__=='__main__':unittest.main()
