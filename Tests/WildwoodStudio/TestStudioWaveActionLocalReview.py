import sys,unittest
from pathlib import Path
W=Path(__file__).resolve().parents[2];sys.path.insert(0,str(W/'Tools'))
from StudioWaveActionLocalReview import inspect,WAVELENGTH
class Test(unittest.TestCase):
    def test_exact_local_fixture(self):
        rows=';'.join(f'{b}:1,2,0,0,0,0,0,1,0,0' for b in range(5))
        bands=';'.join(f'{b}:{w},.3,.2,.1' for b,w in enumerate(WAVELENGTH))
        raw=f'STUDIO_WAVE_ACTION_CELL serial=2 station=0 cell=1,2 weight=1 seconds=2 forcing_seconds=1 wet=1 depth_m=2 wind_mps=3,1 fetch_m=24 band_j={rows}\nSTUDIO_WAVE_ACTION_STATION_BAND serial=2 station=0 bands={bands} hypothetical_footprint_m=.02 actual_gpu_pixels=0\nSTUDIO_WAVE_ACTION_STATION serial=2 station=0 valid=1 slope_variance=1.5 resolved_variance=1 unresolved_variance=.5\n'
        self.assertEqual(len(inspect(raw)),1)
        with self.assertRaises(ValueError):inspect(raw.replace('0:1,2,','0:1,3,'))
        with self.assertRaises(ValueError):inspect(raw.replace('actual_gpu_pixels=0','actual_gpu_pixels=1'))
    def test_native_opt_in_only(self):
        p=(W/'Source/UnwrittenLands/WildwoodStudio/StudioWaveActionPreviewNative.h').read_text()
        self.assertIn('Mode,FParse::Param(FCommandLine::Get(),TEXT("StudioWaveActionCPUStudy"))',p)
        self.assertIn('Forcing->Seconds',p);self.assertIn('Wind.FetchM',p)
        self.assertIn('actual_gpu_pixels=0',p)
if __name__=='__main__':unittest.main()
