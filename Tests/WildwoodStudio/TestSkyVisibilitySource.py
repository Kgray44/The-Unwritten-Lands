import unittest,math
from pathlib import Path
class SkyVisibility(unittest.TestCase):
    def test_cube_projected_hemisphere_quadrature(self):
        n=128;step=2/n;total=0.
        for face in range(5):
            for y in range(n):
                for x in range(n):
                    a=-1+(x+.5)*step;b=1-(y+.5)*step;l=math.sqrt(1+a*a+b*b)
                    z=(1 if face==0 else b)/l
                    if z>0:total+=z*step*step/(l*l*l)
        self.assertLess(abs(total-math.pi),.01)
    def test_actual_depth_and_private_scope(self):
        s=(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio/StudioSkyVisibility.h").read_text()
        for token in ("WITH_EDITOR && UE_BUILD_DEVELOPMENT","StudioSkyVisibility","SCS_SceneDepth","PF_A32B32G32R32F","RCM_MinMax","ReadLinearColorPixels","STUDIO_SKY_CALIBRATION","STUDIO_SKY_VISIBILITY","Capture->DestroyComponent()"):
            self.assertIn(token,s)
        self.assertNotIn("SetIntensity",s)
if __name__=="__main__":unittest.main()
