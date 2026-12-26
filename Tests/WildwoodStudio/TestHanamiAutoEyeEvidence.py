from HanamiAutoEyeEvidence import window
import unittest,math
class History(unittest.TestCase):
 def test_measured_window_and_reject(self):
  s=[dict(eye_frame=100+i*3,scene_frame=98+i*3,time=i*.16,exposure=24.5,luminance=.04,raw_mid=.1,eye_pre=24.5,scene_pre=24.5,fixed="0",hwgi="1",vsm="1",mode="0",method="0",highlight=.6,shadow=.73)for i in range(12)]
  r=dict(samples=12,first_scene=98,last_scene=131,exposure=24.5,luminance=.04,raw_mid=.1,q=.78,extended=1,derived_fixed_ev=math.log2(1/24.5),gain_ratio=1,luminance_ratio=1,raw_ratio=1,fixed="0",release="0")
  self.assertAlmostEqual(window(s,r)["derived_fixed_ev"],math.log2(1/24.5))
  with self.assertRaises(ValueError):window(s[:-1],r)
  s[-1]["eye_frame"]=s[-2]["eye_frame"]
  with self.assertRaises(ValueError):window(s,r)
if __name__=="__main__":unittest.main()
