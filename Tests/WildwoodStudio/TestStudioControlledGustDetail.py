from pathlib import Path
import unittest,sys
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools"))
import StudioControlledGustDetailReview as Review
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class Detail(unittest.TestCase):
    def test_private_geometry_and_latency(self):
        n=(R/"StudioSurfaceWindNative.h").read_text()
        self.assertIn("GustFrontWitness::Scope",n)
        self.assertIn("StudioControlledGustDetail",n)
        self.assertIn("20.,8.,Time,Sample,4.",n)
        self.assertIn('StudioGustCorridorCandidate=',n)
        self.assertIn('TEXT("1")',n)
        c=(R/"StudioSurfaceWindTextureNative.h").read_text()
        self.assertIn("DetailScope",c)
        self.assertIn("STUDIO_GUST_DETAIL_GRID",c)
        self.assertIn("Grid.GridSpacingM",c)
        self.assertIn("Grid.DisplayDelayS",c)
        self.assertIn("Detail?.25:Period",c)
        self.assertIn('TEXT("StudioControlledGustDetail")',(R/"StudioRoute.h").read_text())
    def test_default_and_compatibility(self):
        f=(R/"StudioSurfaceWindField.h").read_text()
        self.assertIn("GridSpacingM=SpacingM,DisplayDelayS=.5",f)
        self.assertIn("A.GridSpacingM==B.GridSpacingM",f)
        self.assertIn("Now-A.DisplayDelayS-A.Seconds",f)
        self.assertIn("Spacing!=SpacingM&&Spacing!=4.",f)
    def test_actual_parameter_receipt(self):
        times=[10.+.125*i for i in range(100)]
        proof={"corridor":{"index":1,"probes":1352},"fallback_samples":0,"times_s":times}
        rows=[]
        for t in times:
            rows.append(f"STUDIO_GUST_DETAIL_SAMPLE clock={t:.6f} before_t={t-.375:.6f} after_t={t-.125:.6f} blend=0.500000 origin_m=4.000,-8.000 spacing_m=4.000 delay_s=0.250 side=9 actual_mid_readback=1 prediction=0 gpu_pixels_verified=0")
        rows.append("STUDIO_WATER_LOCAL_AIR_UPLOAD serial=1 seconds=9.875 grid_origin=4.000,-8.000 valid_nodes=81 wet_nodes=20 cpu_crc=abcd1234 sample_ms=2.100")
        log="\n".join(rows)
        self.assertAlmostEqual(Review.verify(log,proof)["median_display_age_s"],.25)
        with self.assertRaises(AssertionError):Review.verify(log.replace("spacing_m=4.000","spacing_m=8.000"),proof)
        with self.assertRaises(AssertionError):Review.verify(log.replace("blend=0.500000","blend=0.990000"),proof)
if __name__=="__main__":unittest.main()
