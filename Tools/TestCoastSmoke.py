import sys
import unittest


@unittest.skipUnless(sys.platform=="win32","Win64 packaging")
class TestCoastSmoke(unittest.TestCase):
    def test_mesh_and_tile_evidence(self):
        from Package import populated_coast
        trees="GENESIS_GROVE SM_Fir count=212 placement_ms=1\n"
        stone="GENESIS_GROVE SM_BoulderFit count=66 placement_ms=1\n"
        grass="GENESIS_GROVE SM_Marram count=245 placement_ms=1\n"
        tile="GENESIS_MEADOW eye=-48/0 tiles=34 batches=16 patches=684\n"
        self.assertTrue(populated_coast(trees+stone+grass))
        self.assertTrue(populated_coast(trees+stone.replace("Fit","")+grass))
        self.assertTrue(populated_coast(trees+stone+tile))
        self.assertFalse(populated_coast(trees+stone+tile+
            "LogMaterial: Warning: Failed to compile /Game/UnwrittenLands/Environment/M_StoneGrass.M_StoneGrass"))
        stock=trees+stone+tile+"GENESIS_ISLAND digest=65c76b9b vertices=66049 \n"
        stream="GENESIS_CREEK length_m=230.1 vertices=24000 tris=21001 ms=10.4\n"
        self.assertFalse(populated_coast(stock,True))
        self.assertTrue(populated_coast(stock+stream,True))
        shelves=stock.replace("65c76b9b","6670f321")
        self.assertFalse(populated_coast(shelves,True))
        self.assertTrue(populated_coast(shelves+stream,True))
        drainage=stock.replace("65c76b9b","84252641")
        self.assertFalse(populated_coast(drainage,True))
        self.assertTrue(populated_coast(drainage+stream,True))
        joined=stock.replace("65c76b9b","84a44bd3")
        self.assertFalse(populated_coast(joined,True))
        self.assertTrue(populated_coast(joined+stream,True))
        self.assertFalse(populated_coast(joined+stream.replace("24000","0"),True))
        self.assertFalse(populated_coast(joined+stream+"LogMaterial: Warning: Failed to compile M_RiverOutlet",True))
        for asset in ("M_RiverSurf","MI_RiverSurf","M_RiverOutlet"):
            self.assertFalse(populated_coast(drainage+stream+"LogMaterial: Error: Failed to compile "+asset,True))
        self.assertFalse(populated_coast(shelves+stream+"LogMaterial: Error: Failed to compile M_CreekStorm",True))
        self.assertFalse(populated_coast(stock+stream.replace("21001","0"),True))
        for asset in ("M_Rill","M_Estuary","M_Riverbed","M_Alluvium","MI_Alluvium","M_CreekWake",
                      "M_Loam","MI_Loam","M_StreamDeposits","MI_StreamDeposits","M_CreekStreamers",
                      "M_CreekGlints","M_CreekStorm","M_CreekRain","M_CreekDrift","M_CreekFacets",
                      "M_StoneDetail","MI_StoneDetail"):
            self.assertFalse(populated_coast(stock+stream+"LogMaterial: Warning: Failed to compile "+asset,True))
        self.assertTrue(populated_coast(stock.replace("65c76b9b","7bad5eed"),True))
        self.assertTrue(populated_coast(trees.replace("SM_Fir","SM_FirRange")+stone+tile))
        self.assertTrue(populated_coast(trees.replace("SM_Fir","SM_FirNanite")+stone+tile))
        self.assertFalse(populated_coast(trees+stone+tile+
            "LogMaterial: Warning: Material /Game/UnwrittenLands/Environment/M_BreezeSpruce.M_BreezeSpruce "
            "missing usage flag Nanite! Default Material will be used in game."))
        for bad in (trees+stone,stone+grass,trees+tile,trees+stone+tile.replace("684","0"),
                    trees+stone+tile.replace("16","0"),trees+stone.replace("Fit","Bad")+tile):
            self.assertFalse(populated_coast(bad))
