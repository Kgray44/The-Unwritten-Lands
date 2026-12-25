from pathlib import Path
import sys,unittest
R=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(R/"Tools"))
import StudioWaterBufferSeriesReview as B
class Source(unittest.TestCase):
    def test_scope_and_actual_commit(self):
        s=(R/"Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp").read_text()
        self.assertIn("StudioGustSurfaceBuffer=",s)
        self.assertIn("StudioControlledGustDetail",s)
        self.assertIn("GustSurfaceViewMatches",s)
        self.assertIn("STUDIO_GUST_SURFACE_BUFFER_COMPLETE",s)
        self.assertIn("PendingBytes",s)
        self.assertIn("FScreenshotRequest::IsScreenshotRequested()",s)
        self.assertIn("SurfaceMaskBytes",s)
        self.assertIn("StudioGustSurfaceBuffer=",(R/"Source/UnwrittenLands/WildwoodStudio/StudioRoute.h").read_text())
    def test_bad_buffer_identity(self):
        import numpy as np
        lit=np.zeros((40,3),dtype=np.uint8);normal=np.tile([110,130,245],(40,1));rough=np.tile([100,100,100],(40,1))
        B.content_check("WorldNormal",lit,normal)
        B.content_check("Roughness",lit,rough)
        with self.assertRaises(AssertionError):B.content_check("WorldNormal",lit,lit)
        with self.assertRaises(AssertionError):B.content_check("Roughness",lit,normal)
    def test_ordered_view_commit_identity(self):
        rows=["STUDIO_GUST_SURFACE_BUFFER_BEGIN selector=WorldNormal epoch=10.000000 actual_view=1 distinct_process=1"]
        for i in range(60):
            f=100+3*i;t=10.+.25*i
            rows.extend([f"STUDIO_GUST_FRAME_REQUEST index={i} clock={t:.6f} frame={f}",f"STUDIO_GUST_SURFACE_BUFFER_REQUEST index={i} selector=WorldNormal request_frame={f} actual_view=1",f"STUDIO_GUST_SURFACE_BUFFER_COMPLETE index={i} selector=WorldNormal request_frame={f} complete_frame={f+1} bytes=12345 actual_view=1 screenshot_pending=0",f"STUDIO_GUST_FRAME_COMPLETE index={i} clock={t+.01:.6f} frame={f+1} request_clock={t:.6f}"])
        rows.append("STUDIO_GUST_SURFACE_BUFFER_END selector=WorldNormal completed=60 actual_view=1")
        log="\n".join(rows)
        self.assertEqual(len(B.commits(log,"WorldNormal",10.,60)[0]),60)
        with self.assertRaises(AssertionError):B.commits(log.replace("selector=WorldNormal request_frame=100","selector=Lit request_frame=100"),"WorldNormal",10.,60)
        with self.assertRaises(AssertionError):B.commits(log.replace("screenshot_pending=0","screenshot_pending=1",1),"WorldNormal",10.,60)
if __name__=="__main__":unittest.main()
