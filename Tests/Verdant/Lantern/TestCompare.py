"""Synthetic parser-unit tests only; do not establish native gameplay evidence."""
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from Compare import inspect,route,save_snapshot
STOCK_YOUNG={401: 2017, 402: 1662, 403: 1096, 404: 826, 405: 7577, 406: 2188, 407: 254, 408: 851, 409: 269, 410: 115, 503: 6493, 504: 300}
REGROWTH="".join(f"WILDWOOD_YOUNG code={code} form={'Litter_StormStick' if code==408 else 'stock'} total={n} class={0 if code<411 else 3}\n" for code,n in STOCK_YOUNG.items())+"".join(f"WOODLAND_REVEAL first={a} end={b} count={n}\n" for a,b,n in ((0,17,32201),(17,21,397),(21,25,728),(29,33,9283),(33,43,21510)))+"WILDWOOD_REGROWTH proposed=38886 added=32201 ids=eb451bc27edcead2\n"
COMMON='''VALLEY_GENESIS recipe=8 digest=845b1ddb nodes=66049 generation_ms=0.5
VALLEY_MESH points=66049 faces=131072 fields=66049 sampled=66049 stream=80 rate=0.525000
VALLEY_READY recipe=8 available=1 producer=54530107 digest=845b1ddb
WILDWOOD_FOREST digest=845b1ddb trees=2 bodies=2 outside=2 groups=2 ids=abcdef0123456789
WILDWOOD_CANOPY parents=2 snapshot=abcdef01 bytes=100
VERDANT_ARRIVAL placed=1 fallback=0
'''+REGROWTH
WINDWARD=''.join(f'LANTERN_REGION role=canonical_form0 asset=/Game/UnwrittenLands/boulder cell={i},0 count={69 if i==0 else 69 if i<8 else 68}\n' for i in range(44))
# 8*69+36*68 = 3000 ordinary rocks in 44 region cells.
ROCK_REGIONS=''.join(f'LANTERN_REGION role=canonical_form0 asset=/Game/UnwrittenLands/boulder cell={i},0 count={52 if i<23 else 51}\n' for i in range(37))
# 23*52+14*51=1910 Wildwood carriers.
CANONICAL=ROCK_REGIONS+'LANTERN_REGION role=canonical_form101 asset=/Game/UnwrittenLands/fir cell=0,0 count=1\nLANTERN_REGION role=canonical_form202 asset=/Game/UnwrittenLands/alder cell=1,1 count=1\n'
NAMES=('Spawn','Ground','Dense','Edge','Clearing','Bend','Bank','Rock','RockLow','RockHigh','High','Offtrail')
ROCKS="LANTERN_ROCK_CONTACT name=RockLow item=3 low=0.0,0.0,10.0 high=1.0,0.0,20.0 hit=0.2,0.3,0.4 normal=0.0,0.0,1.0\nLANTERN_ROCK_CONTACT name=RockHigh item=3 low=0.0,0.0,10.0 high=1.0,0.0,20.0 hit=0.2,0.3,0.4 normal=0.0,0.0,1.0\n"
def sites(twin):return ''.join(f'LANTERN_SITE name={n} twin={int(twin)} xyz=0.000,0.000,10.000 camera=0.000,-23.000 FOV=90.000\nLANTERN_HABITAT name={n} moisture=.4 exposure=.2 soil=.9 bedrock=.1 slope=.2 shade=.8 channel=20.00 water=10.00\n' for n in NAMES)
MOTION='''LANTERN_MOTION phase=Start xyz=0.0,0.0,10.0 speed=0 yaw=-23
LANTERN_MOTION phase=Walk xyz=250.0,0.0,10.0 speed=200 yaw=-23
LANTERN_MOTION phase=Run xyz=750.0,0.0,10.0 speed=400 yaw=-23
LANTERN_MOTION phase=Look xyz=800.0,0.0,10.0 speed=0 yaw=22
'''
MEADOW_CANONICAL=''.join(f'LANTERN_MEADOW_CANONICAL tile={i},0 count=10\n' for i in range(300))
MEADOW_ART=MEADOW_CANONICAL+''.join(f'LANTERN_MEADOW tile={i},0 mesh=/Game/Foundry/Scans/Grass/grass_{i%17} count=10\n' for i in range(300))
GRASS_MODES="".join(f"LANTERN_STATIC_BLEND mesh=/Game/Foundry/Scans/Grass/grass_{i} material=/Game/Foundry/Scans/Grass/grass_medium_01 blend=2 regular=1\n" for i in range(17))

PATCHES=''.join(f'LANTERN_FERN_PATCH mesh=/Game/Foundry/Scans/Fern/fern_{i} count=128\n'+''.join(f'LANTERN_REGION role=forest_fern_patch asset=/Game/Foundry/Scans/Fern/fern_{i} cell={i},{j} count=32\n' for j in range(4)) for i in range(4))
PEBBLES="LANTERN_PEBBLE_PATCH mesh=/Game/Foundry/Scans/Stone/rock count=144\n"+"".join(f"LANTERN_REGION role=rock_pebble_patch asset=/Game/Foundry/Scans/Stone/rock cell={i},0 count=12\n" for i in range(12))
TWIGPATH="/Game/Megaplant_Library/Tree_Norway_Spruce/Instances/Branch_Norway_Spruce_Hanging_Dead_02.Branch_Norway_Spruce_Hanging_Dead_02"
TWIGS=f"LANTERN_UNDERWOOD role=Litter_StormStick mesh={TWIGPATH} count=851\n"+"".join(f"LANTERN_REGION role=Litter_StormStick asset={TWIGPATH} cell={i},0 count={71 if i<11 else 70}\n" for i in range(12))
BRANCHPATHS=["/Game/Megaplant_Library/Tree_Norway_Spruce/Instances/"+x+"."+x for x in ("Branch_Norway_Spruce_Dead_02","Branch_Norway_Spruce_Dead_03","Branch_Norway_Spruce_Hanging_Dead_01","Branch_Norway_Spruce_Hanging_Dead_02")]
BRANCHES="".join(f"LANTERN_BRANCH_PATCH mesh={path} count=64\n"+"".join(f"LANTERN_REGION role=forest_branch_patch asset={path} cell={i},{j} count=16\n" for j in range(4)) for i,path in enumerate(BRANCHPATHS))
LIVE_UNDERWOOD="".join(f"LANTERN_UNDERWOOD_LIVE code={code} mesh={TWIGPATH if code==408 else '/Game/Foundry/Scans/Fern/fern_0' if code>=503 else '/Game/UnwrittenLands/stock_litter'} count={n} visible=1 registered=1\n" for code,n in STOCK_YOUNG.items())
LIVE_VALE="LANTERN_VALE_LIVE code=503 mesh=/Game/Foundry/Scans/Fern/fern_0 count=200 material=source\nLANTERN_VALE_LIVE code=590 mesh=/Game/UnwrittenLands/stock_litter count=12 material=stock\n"
ART=MEADOW_ART+GRASS_MODES+PATCHES+PEBBLES+TWIGS+BRANCHES+LIVE_UNDERWOOD+LIVE_VALE+ROCK_REGIONS.replace('canonical_form0','form0').replace('/Game/UnwrittenLands/boulder','/Game/Foundry/Scans/Stone/rock')+'''LANTERN_STEM_VISUALS count=2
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
LANTERN_GROUND_POLICY source_primary=1 physical=unchanged microrelief_cm=2.8 parallax_steps=6
LANTERN_FLOOR scan=wjvpaff cliff=xibjbg3 parent=MI_LanternWildwoodGround
LANTERN_DRAW form=101 mesh=/Game/Megaplant_Library/spruce count=1
LANTERN_DRAW form=202 mesh=/Game/BlackAlder/alder count=1
LANTERN_ROOT mesh=/Game/Foundry/Scans/Roots/a count=1
LANTERN_LEGACY landscape=Fungi count=7
'''+''.join(f'LANTERN_REGION role=test asset=/Game/Foundry/Scans/{r}/scan cell={x},{y} count=1\n' for x,r in enumerate(('Grass','Fern','Flower','Moss')) for y in range(4))
class ParserTests(unittest.TestCase):
    def setUp(self):
        self.temp=TemporaryDirectory(); self.root=Path(self.temp.name); self.c=self.root/'c.log';self.t=self.root/'t.log'
        self.control=WINDWARD+'LANTERN_ROUTE command=LanternControl ok=1\n'+COMMON+CANONICAL+MEADOW_CANONICAL+ROCKS+sites(False)+MOTION
        self.twin=WINDWARD+'LANTERN_ROUTE command=LanternTwin ok=1\n'+COMMON+CANONICAL+ART+ROCKS+sites(True)+MOTION+'LANTERN_ROUTE command=LanternOpen ok=1\nLANTERN_ROUTE command=LanternReturn ok=1\nLANTERN_ROUTE command=LanternLeave ok=1\n'+WINDWARD+'LANTERN_ROUTE command=LanternTwin ok=1\n'+COMMON+CANONICAL+ART+'\n'.join(sites(True).splitlines()[:2])+'\n'
        self.c.write_text(self.control);self.t.write_text(self.twin)
    def tearDown(self): self.temp.cleanup()
    def test_native_parser_accepts_only_complete_shapes(self):
        receipt=inspect(self.c,self.t);self.assertEqual(receipt['reentry'],'PASS');self.assertEqual(receipt['unsupported_legacy_roles'],{'landscape=Fungi':7});self.assertGreaterEqual(len(receipt['regions']),37);self.assertEqual(receipt['exact_physical_art_region_cells'],39);self.assertEqual(receipt['wildwood_replaced_rocks']['count'],1910)
    def test_missing_actual_rock_rejected(self):
        self.t.write_text(self.twin.replace('role=form0 asset=/Game/Foundry/Scans/Stone/rock cell=0,0 count=52','role=form0 asset=/Game/Foundry/Scans/Stone/rock cell=0,0 count=51',1))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_windward_ordinary_scope_rejected(self):
        self.t.write_text(self.twin.replace('role=canonical_form0 asset=/Game/UnwrittenLands/boulder cell=0,0 count=69','role=canonical_form0 asset=/Game/UnwrittenLands/boulder cell=0,0 count=68',1))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_reentry_terrain_mismatch(self):
        a,b=self.twin.split('LANTERN_ROUTE command=LanternLeave ok=1',1);self.t.write_text(a+'LANTERN_ROUTE command=LanternLeave ok=1'+b.replace('845b1ddb','cdc194a5'))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_missing_stem_visual_identity_rejected(self):
        self.t.write_text(self.twin.replace('rejected_wrong_root=2','rejected_wrong_root=1'))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_meadow_missing_unique_tile_rejected(self):
        self.t.write_text(self.twin.replace('LANTERN_MEADOW tile=0,0 mesh=/Game/Foundry/Scans/Grass/grass_0 count=10\n','',1))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_fern_patch_coverage_rejected(self):
        self.t.write_text(self.twin.replace('LANTERN_FERN_PATCH mesh=/Game/Foundry/Scans/Fern/fern_0 count=128','LANTERN_FERN_PATCH mesh=/Game/Foundry/Scans/Fern/fern_0 count=1',1))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_missing_pebble_regions_rejected(self):
        self.t.write_text(self.twin.replace(PEBBLES,'',1))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_flat_ground_policy_rejected(self):
        self.t.write_text(self.twin.replace('microrelief_cm=2.8 parallax_steps=6','microrelief_cm=0 parallax_steps=0',1))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_twig_native_count_and_source_rejects_fallback(self):
        for bad in (self.twin.replace('count=851','count=850',1),
                    self.twin.replace(TWIGPATH,'/Game/StockTwig.StockTwig'),
                    self.twin.replace(TWIGS,'LANTERN_LEGACY underwood=Litter_StormStick count=851\n',1)):
            self.t.write_text(bad)
            with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_canonical_habitat_difference_rejected(self):
        self.t.write_text(self.twin.replace('LANTERN_HABITAT name=Dense moisture=.4','LANTERN_HABITAT name=Dense moisture=.5',1))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_missing_branch_variants_rejected(self):
        self.t.write_text(self.twin.replace(BRANCHES,'',1))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_hidden_underwood_fallback_not_mistaken_for_live_art(self):
        for broken in (self.twin.replace('WILDWOOD_REGROWTH proposed=38886 added=32201 ids=eb451bc27edcead2','WILDWOOD_REGROWTH fallback=prior',1),
                       self.twin.replace(LIVE_UNDERWOOD,'',1),
                       self.twin.replace('LANTERN_UNDERWOOD_LIVE code=401','LANTERN_UNDERWOOD_HIDDEN code=401',1),
                       self.twin.replace(LIVE_VALE,'LANDSCAPE stock fallback phase=8 item=31\n',1),
                       self.twin.replace(LIVE_VALE,'',1)):
            self.t.write_text(broken)
            with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_missing_regular_grass_rendering_rejected(self):
        self.t.write_text(self.twin.replace(GRASS_MODES,'',1))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_invalid_nanite_translucent_source_rejected(self):
        self.t.write_text(self.twin.replace(ART,ART+'LogNanite: Warning: Invalid material [grass_medium_01] used on Nanite static mesh [grass_medium_01_tiny_f_LOD0]\n',1))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_actual_material_fallback_rejected(self):
        self.t.write_text(self.twin.replace(ART,ART+'LogMaterial: Warning: Material /Game/Foundry/Scans/Grass missing usage flag InstancedStaticMeshes! Default Material will be used in game.\n'))
        with self.assertRaises(AssertionError):inspect(self.c,self.t)
    def test_render_thread_shader_usage_fallback_rejected(self):
        self.t.write_text(self.twin.replace(ART,ART+'LogMaterial: Had to pass SMU back to game thread. Please fix material usage flag InstancedStaticMeshes on /Game/Foundry/Scans/Grass\n'))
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
