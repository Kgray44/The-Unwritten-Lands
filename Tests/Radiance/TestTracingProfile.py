import unittest
from TracingProfile import audit_gpu, inspect

def row(label,ms=0.1):
    return f"LogRHI: Display: ┃ foo ┃ {ms:.3f} ms ┃ bar ┃ {ms:.3f} ms ┃ {label} ┃"

def gpu(on,unrelated=False):
    lines=["LogRHI: Display: GPU Profile for Frame 20 - Graphics pipeline 0 - GPU 0",
           row("BasePass"),row("LumenScreenProbeGather"),row("LumenReflections")]
    if on:
        lines += [row("LumenScreenProbeGatherHardwareRayTracingIndirectArgsCS",0),
                  row("ReflectionHardwareRayTracingCS default"),row("RayTracingScene")]
    if unrelated:
        lines += [row("RayTracedShadow (spp=1)"),row("RayTracingScene")]
    return "\n".join(lines)

def phase(name,on,x=1,exposure=1,bias=0,unrelated=False):
    def marker(boundary,frame):
        return f"RADIANCE_PROFILE phase={name} boundary={boundary} frame={frame} xyz={x},2,3 aim=0,0,0 fov=83 luminance=1 fixed_exposure=1"
    rows=[marker("begin",10),gpu(on,unrelated)]
    rows += [f"RAD_VIEW f={f} other=1 evBias={bias} exposure={exposure} luminance=1" for f in range(11,30)]
    rows += [marker("end",50)]
    return "\n".join(rows)

class TracingProfileTest(unittest.TestCase):
    def test_exact_live_and_cold_states(self):
        result=inspect("\n".join([phase("On",True),phase("LiveOff",False,unrelated=True),phase("LiveOn",True)]),{"On":True,"LiveOff":False,"LiveOn":True})
        self.assertTrue(result["On"]["gi"])
        self.assertFalse(result["LiveOff"]["reflections"])
        self.assertEqual(result["LiveOn"]["samples"],19)
        self.assertFalse(inspect(phase("ColdOff",False),{"ColdOff":False})["ColdOff"]["gi"])
    def test_on_cannot_borrow_evidence_from_other_phase(self):
        with self.assertRaisesRegex(ValueError,"Unexpected HW paths"):
            inspect(phase("On",False)+"\n"+phase("LiveOff",False)+"\n"+phase("LiveOn",True),{"On":True,"LiveOff":False,"LiveOn":True})
    def test_off_cannot_be_empty_or_still_hw(self):
        with self.assertRaisesRegex(ValueError,"Unexpected HW paths"):
            audit_gpu(gpu(True),False)
        with self.assertRaisesRegex(ValueError,"Missing rendered"):
            audit_gpu("LogRHI: Display: GPU Profile for Frame 20",False)
    def test_no_header_or_unrelated_print(self):
        with self.assertRaisesRegex(ValueError,"actual GPU frame"):
            audit_gpu(row("LumenScreenProbeGatherHardwareRayTracing"),True)
        with self.assertRaisesRegex(ValueError,"Unexpected HW paths"):
            audit_gpu(gpu(False)+"\nWarning LumenScreenProbeGatherHardwareRayTracing ReflectionHardwareRayTracing",True)
    def test_mismatched_camera_or_exposure(self):
        for changed in (phase("LiveOff",False,x=2),phase("LiveOff",False,exposure=1.2),phase("LiveOff",False,bias=.1)):
            with self.assertRaises(ValueError):
                inspect(phase("On",True)+"\n"+changed,{"On":True,"LiveOff":False})
    def test_missing_or_repeated_boundaries(self):
        for broken in (phase("On",True)+"\n"+phase("On",True),phase("On",True).replace("boundary=end","boundary=begin")):
            with self.assertRaisesRegex(ValueError,"boundaries"):
                inspect(broken,{"On":True})
    def test_multiple_gpu_frames_rejected(self):
        with self.assertRaisesRegex(ValueError,"one actual GPU"):
            audit_gpu(gpu(True)+"\nLogRHI: Display: GPU Profile for Frame 21",True)

if __name__=="__main__":
    unittest.main()
