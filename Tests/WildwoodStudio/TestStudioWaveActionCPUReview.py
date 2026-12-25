from pathlib import Path
import sys,unittest
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'Tools'))
from StudioWaveActionCPUReview import inspect
def fixture(breeze=False):
    s=['STUDIO_WAVE_ACTION_PREVIEW_BEGIN seconds=0.250000 side=11 spacing_m=2 prior=phillips_hwang_equilibrium_fetch initial_theoretical=1 measured_inland=0 seed_source=1 current_solved=0 renderer_bound=0']
    for i in range(1,6):
        wind=(i-1)*.1 if breeze else 0
        s+=['STUDIO_WAVE_ACTION_PREVIEW_SAMPLE serial=%d seconds=%.6f held_forcing_seconds=%.6f seed_source=1 actual_owner=1 initial_theoretical=1 measured_inland=0 renderer_bound=0 width=110 height=11 bins=40 wet_cells=8 initial_j=0 current_j=%.9f wind_j=%.9f linear_seed_j=%.9f exponential_wind_j=0 viscous_j=0 saturation_j=0 shore_j=0 boundary_j=0'%(i,i*.25,max(1,i-1)*.25,wind,wind,wind),
            'STUDIO_WAVE_ACTION_ATLAS serial=%d seconds=%.6f world=1 terrain=2 geometry=3 origin_m=12,0 spacing_m=2 width=121 height=11 atlas_cpu_crc=abcde123 wet_cells=8 render_bound=0'%(i,i*.25)]
        if i==2:s+=['STUDIO_WAVE_ACTION_STATIONS_BEGIN serial=2 seconds=0.500000 actual_corridor=1']
        if i>=2:
            for j in range(3):s+=['STUDIO_WAVE_ACTION_STATION serial=%d station=%d seconds=%.6f xy_m=%d,0 valid=1 slope_variance=%.12f resolved_variance=%.12f unresolved_variance=%.12f hypothetical_footprint_m=.02 actual_gpu_pixels=0'%(i,j,i*.25,j,wind,wind*.4,wind*.6)]
    return '\n'.join(s)
class Test(unittest.TestCase):
    def test_actual_scope_contract(self):
        for b in (False,True):
            self.assertEqual(inspect(fixture(b),b)['samples'],5)
    def test_exact_owner_prefix(self):
        with self.assertRaises(ValueError):inspect(fixture().replace("PREVIEW_BEGIN","BEGIN"),False)
        with self.assertRaises(ValueError):inspect(fixture()+"\nSTUDIO_WAVE_ACTION_PREVIEW_HOLD seconds=1 reason=native",False)
    def test_hold(self):
        for a,b in [('valid=1','valid=0'),('seed_source=1','seed_source=0'),('geometry=3','geometry=4'),('actual_gpu_pixels=0','actual_gpu_pixels=1'),('wind_j=0.100000000','wind_j=0.200000000')]:
            raw=fixture(True).replace(a,b,1)
            if a=='geometry=3':raw=raw.replace('geometry=4','geometry=5',1)
            with self.assertRaises(ValueError):inspect(raw,True)
if __name__=='__main__':unittest.main()
