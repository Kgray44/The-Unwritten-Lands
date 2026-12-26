from pathlib import Path
import math
import unittest

ROOT=Path(__file__).resolve().parents[2]
def deproject_cm(matrix, pixel_x, pixel_y, width, height, device_z):
    """Unreal row-vector clip-to-world; device Z is native reversed-Z."""
    assert width>0 and height>0 and 0<=pixel_x<width and 0<=pixel_y<height
    assert 0<device_z<=1 and len(matrix)==4 and all(len(r)==4 and all(math.isfinite(v) for v in r) for r in matrix)
    clip=(2*(pixel_x+.5)/width-1, 1-2*(pixel_y+.5)/height, device_z, 1)
    h=[sum(clip[i]*matrix[i][j] for i in range(4)) for j in range(4)]
    assert math.isfinite(h[3]) and abs(h[3])>1e-12
    return tuple(v/h[3] for v in h[:3])

class Test(unittest.TestCase):
    def test_native_matrix_and_frame(self):
        source=(ROOT/'Source/UnwrittenLands/Radiance/HanamiTerrainRawRender.h').read_text()
        self.assertIn('S.Result.ClipToWorld=V.ViewMatrices.GetClipToWorld()',source)
        self.assertIn('S.Result.Jitter=V.ViewMatrices.GetTemporalAAJitter()',source)
        self.assertIn('S.Result.ViewOrigin=V.ViewMatrices.GetViewOrigin()',source)
        self.assertLess(source.index('S.Result.ClipToWorld='),source.index('AddEnqueueCopyPass'))
        self.assertIn('S.Result.Frame=Frame',source)
        log=(ROOT/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text()
        self.assertIn('STUDIO_HANAMI_TERRAIN_RAW_PROJECTION frame=%llu',log)
        self.assertIn('STUDIO_HANAMI_TERRAIN_RAW_PROJECTION_ROW frame=%llu row=%d',log)
        self.assertIn('Result.ClipToWorld.M[Row][Col]',log)
        self.assertIn('pixel_center=0.5 matrix=row_vector_clip_to_world_cm',log)
        self.assertIn('terrain raw actual projection nonfinite',log)
    def test_reversed_z_with_asymmetric_jitter_and_translation(self):
        # Synthetic example: actual depth is 1000cm; a half-pixel horizontal
        # projection jitter is nonzero and must not be discarded.
        # World axes: right,+up,+forward; origin=(123,-456,789)cm.
        near=10.; jx=.5/(1280/2); jy=-.25/(720/2)
        m=((1.,0,0,0),(0,1.,0,0),(123/near,-456/near,789/near,1/near),(-jx,-jy,1.,0))
        z=near/1000.
        actual=deproject_cm(m,1000,600,1280,720,z)
        x=123+(2*1000.5/1280-1-jx)*1000.
        y=-456+(1-2*600.5/720-jy)*1000.
        for a,b in zip(actual,(x,y,1789.)):self.assertAlmostEqual(a,b,places=9)
        unjittered=deproject_cm((m[0],m[1],m[2],(0,0,1,0)),1000,600,1280,720,z)
        self.assertGreater(abs(unjittered[0]-actual[0]),.7)
        self.assertGreater(abs(unjittered[1]-actual[1]),.6)
    def test_background_refused(self):
        with self.assertRaises(AssertionError):deproject_cm(((1,0,0,0),)*4,0,0,1280,720,0)

if __name__=='__main__':unittest.main()
