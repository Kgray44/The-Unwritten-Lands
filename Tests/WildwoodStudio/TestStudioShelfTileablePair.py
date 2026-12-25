import unittest
from pathlib import Path
from StudioShelfTileablePairEvidence import inspect, SCENES, MAPS, ROCK
ROOT=Path(__file__).resolve().parents[2]
class Test(unittest.TestCase):
    def test_exact_new_private_route_only(self):
        src=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioGroundNative.cpp').read_text();pair=src.split('if(bShelfTileablePair){',1)[1].split('else if(bTileable||bTileableWitness)',1)[0]
        for required in ('!bTileable||bTileableWitness','!bShelfSite||!bSlopeWitness','!FApp::IsUnattended()','!WITH_EDITOR || !UE_BUILD_DEVELOPMENT','D:/UnwrittenLands/Tests','WayfinderTest-Studio-Coverage-SteepSlope-TileableRock-ShelfPair-','StudioHydraulicWitness','StudioHydraulicCloseWitness','StudioSeatWitness','StudioFixedEV','StudioMaterialMatched','StudioSurfaceReadback','StudioGroundArtTrial'):
            self.assertIn(required,pair)
        self.assertIn('bTileable?TileableRock:bSlopeLayerDiagnostic',src)
        self.assertIn('bTileable?TileableRockBase:RockBase',src)
        self.assertIn('STUDIO_SHELF_TILEABLE_PAIR admitted=1',src)
        for path in ('StudioRoute.h','StudioBermudaTrialNative.cpp'):
            self.assertIn('TEXT("StudioShelfTileableRockPair")',(ROOT/'Source/UnwrittenLands/WildwoodStudio'/path).read_text())
        self.assertNotIn('TEXT("StudioShelfTileableRockPair")',(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioReviewedPreviewNative.cpp').read_text())
    @staticmethod
    def fixture(trial):
        out=[f'STUDIO_SHELF_TILEABLE_PAIR admitted=1 physical_arm={int(trial)} exact_tileable_rock=1 ordinary_lit_route=1 old_atlas_fallback=0',f'STUDIO_GROUND mode=private_tileable_rock_trial admitted=1 actual=MI_WildwoodStudioGroundTileableRock uv_tile_cm=200 channels=moisture_canopy_rock_exposure geometry={"distinct_physical_revision" if trial else "unchanged"}','STUDIO_COVERAGE_LOCAL PASS regions=6 diagnostic_relocations=1 local_walks=6 close_ground=6']
        for scene in SCENES:
            for p in MAPS:
                n=4096 if p.startswith('Soil') else 2048;m=13 if n==4096 else 12;d=f'{n}x{n}';asset=ROCK.get(p,'/Game/fixture')
                out.append(f'STUDIO_GROUND_TEXTURE scene=Coverage{scene} parameter={p} bound=1 source={d} expected={n} source_exact=1 default=0 resource=1 virtual=0 platform={d} available_mips={m} resident_mips={m} resident_extent_estimate={d} asset={asset}')
        return '\n'.join(out)
    def test_actual_parser_contract(self):
        for trial in (False,True):
            log=self.fixture(trial);self.assertEqual(inspect(log,trial)['actual_tileable_rock_bindings'],18)
            for wrong in (log.replace(ROCK['RockBase'],'/Game/OldAtlas'),log.replace('resident_mips=12','resident_mips=11',1),log.replace('ordinary_lit_route=1','ordinary_lit_route=0'),log+'\nSTUDIO_COVERAGE FAIL',log.replace('private_tileable_rock_trial','private_height_blend_trial'),log.rsplit('\n',1)[0]):
                with self.assertRaises(ValueError):inspect(wrong,trial)
if __name__=='__main__':unittest.main()
