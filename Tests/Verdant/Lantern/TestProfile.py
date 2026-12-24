"""Test timing-window admission; synthetic rows, not game performance."""
import unittest
from Profile import SITES,WINDOW,windows,uncapped_route,verify_uncapped_log
from tempfile import TemporaryDirectory
from pathlib import Path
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
    def test_uncapped_route_excludes_screenshots_and_samples_2160_frames(self):
        route=uncapped_route(True);self.assertNotIn('Shot',route);self.assertNotIn('BookRoute Frame',route)
        self.rows=[]
        for name in SITES:
            self.rows.append(['Cmd: Genesis.BookRoute LanternSite'+name,'20','5','10','3000'])
            self.rows.extend([['','20','5','10','3000'] for _ in range(320)])
        r=windows(self.header,self.rows,uncapped=True);self.assertEqual(r['aggregate_uncapped_frames']['samples'],2160);self.assertEqual(r['aggregate_uncapped_frames']['mean_fps'],50)
    def test_uncapped_log_rejects_fixed_clock(self):
        with TemporaryDirectory() as root:
            p=Path(root)/'native.log';p.write_text('LogInit: Command Line: -fps=24 -ExecCmds="t.MaxFPS 0,r.VSync 0"\nGENESIS_BUILD Build 251 revision=aabb\nLogExit: Exiting.\n')
            with self.assertRaises(ValueError):verify_uncapped_log(p)
            p.write_text('LogInit: Command Line: -ExecCmds="t.MaxFPS 0,r.VSync 0"\nGENESIS_BUILD Build 251 revision=aabb\n'+''.join(f'LANTERN_CLOCK name={name} cap=0.0000 vsync=0 fixed=0 benchmark=0\n' for name in SITES)+'LogExit: Exiting.\n')
            self.assertEqual(verify_uncapped_log(p),('251','aabb'))
    def test_missing_scope_is_unmeasured(self):
        self.assertIsNone(windows(self.header,self.rows)['sites']['Dense']['gauges']['RHI/DrawCalls'])
    def test_shot_inside_window_rejected(self):
        self.rows[35][0]='Cmd: Shot'
        with self.assertRaises(ValueError): windows(self.header,self.rows)
    def test_unmatched_site_rejected(self):
        self.rows[0][0]=''
        with self.assertRaises(ValueError):windows(self.header,self.rows)
if __name__=='__main__':unittest.main()
