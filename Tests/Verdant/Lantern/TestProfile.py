"""Test timing-window admission; synthetic rows, not game performance."""
import unittest
from Profile import SITES,WINDOW,windows
class ProfileTest(unittest.TestCase):
    def setUp(self):
        self.header=['EVENTS','FrameTime','GameThreadTime','GPUTime','GPUMem/LocalUsedMB']
        self.rows=[]
        for name in SITES:
            self.rows.append(['Cmd: Genesis.BookRoute LanternSite'+name,'40','5','10','3000'])
            self.rows.extend([['','40','5','10','3000'] for _ in range(55)])
    def test_fixed_step_never_claims_fps(self):
        result=windows(self.header,self.rows)
        self.assertIsNone(result['aggregate_uncapped_frames']);self.assertEqual(result['sites']['Dense']['timings_ms']['GPUTime']['median'],10)
        self.assertEqual(result['sites']['Dense']['timings_ms']['GPUTime']['n'],WINDOW)
    def test_missing_scope_is_unmeasured(self):
        self.assertIsNone(windows(self.header,self.rows)['sites']['Dense']['gauges']['RHI/DrawCalls'])
    def test_shot_inside_window_rejected(self):
        self.rows[35][0]='Cmd: Shot'
        with self.assertRaises(ValueError): windows(self.header,self.rows)
    def test_unmatched_site_rejected(self):
        self.rows[0][0]=''
        with self.assertRaises(ValueError):windows(self.header,self.rows)
if __name__=='__main__':unittest.main()
