from pathlib import Path
import unittest
S=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class WideMeadow(unittest.TestCase):
    def test_distinct_geography_no_default(self):
        h=(S/"StudioTerrain.h").read_text()
        c=(S/"StudioRosewaterMeadowContract.h").read_text()
        self.assertIn("RosewaterWideMeadowTerrainVersion=4",h)
        self.assertIn("Version=TerrainVersion",h)
        self.assertIn("!R.GroundMeso&&!R.Hummocks&&!R.RockShelf&&!R.ExistingSave",c)
        self.assertIn("Terrain.Version!=RosewaterTerrainVersion",c)
    def test_exact_water_and_real_dry_shape(self):
        l=(S/"StudioRosewaterLayout.h").read_text()
        self.assertIn("Smooth(1.22,1.52,R)",l)
        self.assertIn("1.-Smooth(.68,.79",l)
        self.assertIn("ChannelHalfWidth(L,Y)+10.",l)
        self.assertIn("WideMeadowGradeHeight",l)
        self.assertIn("WideMeadowTerrainWeight(L,X,Y)*BoundedMeadowDelta(Delta)",l)
        self.assertIn("12.+4.*std::tanh((A-12.)/4.)",l)
        self.assertIn("const double Height=L.Stage+.13*(ShoulderR-1.)*ShoreM",l)
        self.assertIn("L.WideMeadow?Point{L.LakeX+L.RX+L.E*.075",l)
        self.assertIn("L.WideMeadow?1.-.32*WideMeadowWeight",l)
    def test_shared_biome_no_stacking(self):
        m=(S/"HanamiMappedBiome.h").read_text()
        p=(S/"StudioBiomePopulation.h").read_text()
        a=(S/"StudioAdaptiveField.h").read_text()
        self.assertIn("rosewater-wide-meadow-v1",m)
        self.assertIn("Meadow.InnerM=.13*L.E;Meadow.OuterM=.26*L.E",m)
        self.assertIn("WideMeadow!=(Terrain.Version==RosewaterWideMeadowTerrainVersion)",p)
        self.assertIn("Field.GetRecipe().Version!=RosewaterTerrainVersion",a)
        self.assertIn("BaselineRecipe.Version=RosewaterTerrainVersion",a)
        self.assertIn("Intent=StudioAdaptiveIntents(BaselineField,Width)",a)
        self.assertIn("const auto Q=Field.SurfaceSample(X,Y)",a)
        f=(S/"StudioBiomeField.h").read_text()
        self.assertIn("R.Version==RosewaterWideMeadowTerrainVersion&&PhysicalMeadowRegion",f)
        self.assertIn("1.-Smooth(.16,.30,Physical.Slope)",f)
if __name__=="__main__":unittest.main()
