import unittest
from AlderMotionV3 import V2,V3,OLD,NEW,V3_SHA
from AlderMotionV2 import V2_SHA
from hashlib import sha256
class JuvenileFlutter(unittest.TestCase):
    def test_exact_scoped_shader_change(self):
        self.assertEqual(V3.replace(NEW,OLD),V2)
        self.assertNotEqual(V3_SHA,V2_SHA)
        self.assertEqual(V3_SHA,sha256(V3.encode()).hexdigest())
        self.assertIn("float root=smoothstep(0.025,0.16,z);",V3)
        self.assertIn("float3 bounded=authored*rsqrt(1.0+ratio*ratio);",V3)
        self.assertIn("return WindRatio>0.0 ? bounded+fine : float3(0,0,0);",V3)
        self.assertIn("saturate(AuthorBranchMask)",V3)
        self.assertIn("lerp(0.0034,0.022,young)",V3)
        self.assertIn("lerp(0.0025,0.016,young)",V3)
if __name__=="__main__":unittest.main()
