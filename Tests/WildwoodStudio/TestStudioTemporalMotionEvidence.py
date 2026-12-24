import unittest
from StudioTemporalMotionEvidence import inspect
def fixture():
    lines=["STUDIO_TEMPORAL_1600 COMPLETE","STUDIO_TEMPORAL_CAMERA_CACHE phase=Pan frame=10 blur=.12 max=2 override=1"]
    for phase,start,end,count,yaw,dist,sec in (("Pan",10,120,100,32,0,6.2),("Walk",130,170,30,0,150,1.7)):
        lines += [f"STUDIO_TEMPORAL_WINDOW_BEGIN phase={phase} frame={start} screenshot=0",
                  f"STUDIO_TEMPORAL_WINDOW_END phase={phase} start_frame={start} end_frame={end} seconds={sec} frames={count} skipped=0 gpu_samples={count} raster_samples={count} yaw_abs_max={yaw} distance_cm={dist} wall_p95_ms=14 wall_p99_ms=18 engine_p95_ms=14 engine_p99_ms=18 gpu_latest_p95_ms=12 gpu_latest_p99_ms=15 gust_min=.05 gust_max=.25 screenshot=0"]
    def render(f):return f"STUDIO_TEMPORAL_RENDER frame={f} primary=1920,1200 output=2560,1600 target=2560,1600 fixed=1 ev=2.0 gi=1 diffuse=1 direct=1 sky=1 fog=1 hdr=0 hdr_target=0 blur=0.12 blur_max=2 blur_quality=3 dof_quality=2 history_pct=100"
    lines += [render(f) for f in (12,24,36,48,60,72,84,96,108,120,132,144,156,168)]
    for n,role in enumerate(("Canopy","Ground")):
        for i in range(3):
            f=200+n*40+i*10;lines += [f"STUDIO_TEMPORAL_CAMERA_CACHE phase=Temporal{role}{'ABC'[i]} frame={f} blur=.12 max=2 override=1",f"STUDIO_TEMPORAL_CAPTURE role={role} frame={f} sample={i} time={f} gust={i*.1} camera_drift_cm=0 angle_deg=0 screenshot=1",f"STUDIO_CAPTURE_READY stage=ForestTemporal{role}{'ABC'[i]} frame={f} shaders=0 assets=0 compiling=0 editor_manager=1 streak=8",f"STUDIO_MATERIAL_SHOT shot=Temporal{role}{'ABC'[i]} frame={f} visual=0 buffer=Lit",render(f)]
    return "\n".join(lines)
class Test(unittest.TestCase):
    def test_valid(self):
        x=inspect(fixture(),None,2.0,False);self.assertTrue(x["gust_change_observed"]);self.assertFalse(x["hdr_qualified"])
    def test_rejections(self):
        for before,after in (("output=2560,1600","output=1280,720"),("hdr=0","hdr=1"),("gpu_samples=100","gpu_samples=2"),("yaw_abs_max=32","yaw_abs_max=1"),("distance_cm=150","distance_cm=10"),("ev=2.0","ev=1.0"),("frame=200 sample=0","frame=100 sample=0"),("camera_drift_cm=0","camera_drift_cm=10")):
            with self.subTest(before=before),self.assertRaises(ValueError):inspect(fixture().replace(before,after,1),None,2.0,False)
if __name__=="__main__":unittest.main()
