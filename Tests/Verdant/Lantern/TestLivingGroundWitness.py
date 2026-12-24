"""Fast source-only negative tests of the real capture admission logic."""
import unittest
from LivingGroundWitness import paired_context,measured_status


def fixture():
    rows=[('asset.Tree','material','actual_gpu_dynamic_wind','0,0,0','100','1,2,3','0,0,0')]
    calm=('asset.Tree','calm','800,700','800,300','600,400','1000,400','1600,900','1,2,3,4,5','80')
    breeze=(calm[0],'breeze',*calm[2:])
    wind=[('calm','0','0'),('breeze','6','0')]
    text='\n'.join(['LANTERN_WIND state=calm speed=0.000 amplitude=0.000 camera=1,2,3,4,5','LANTERN_WIND state=breeze speed=6.000 amplitude=1.000 camera=1,2,3,4,5','LANTERN_WIND_CAMERA_VISIBILITY pawn_hidden=1 attached=0 newly_hidden=2 sightline=3','LANTERN_WIND_CAMERA_RESTORE restored=2 remaining=0','LANTERN_ROUTE command=LanternLeave ok=1'])
    return text,rows,[calm,breeze],wind


class Context(unittest.TestCase):
    def test_exact_native_context_shape(self):self.assertTrue(paired_context(*fixture()))
    def test_tree_camera_shift_is_not_motion(self):
        t,r,p,w=fixture();p[1]=(*p[1][:7],'1,2,3,4,6','80')
        with self.assertRaises(AssertionError):paired_context(t,r,p,w)
    def test_unrestored_scene_or_missing_return(self):
        t,r,p,w=fixture()
        for damaged in (t.replace('remaining=0','remaining=1'),t.replace('LanternLeave ok=1','LanternLeave ok=0')):
            with self.assertRaises(AssertionError):paired_context(damaged,r,p,w)
    def test_small_native_rounding_drift(self):
        t,r,p,w=fixture();p[1]=(*p[1][:2],'800.02,700',*p[1][3:]);self.assertTrue(paired_context(t,r,p,w))
    def test_missing_actual_breeze(self):
        t,r,p,w=fixture();w[1]=('breeze','0','0')
        with self.assertRaises(AssertionError):paired_context(t,r,p,w)
    def test_capture_is_not_qualification(self):
        result={'identity':{'example':'synthetic test'},'source':'synthetic source','lighting':[{'status':'PASS'} for _ in range(4)],'matched':True,'wind':{'status':'MEASURED','all_motion_observed':True,'all_tree_motion_observed':True,'sampled_skeletal_motion_observed':True,'young_roster':{'residual_motion_required':False}},'shadow_regressions':{'software':[],'hardware':[]}}
        self.assertEqual(measured_status(result),'MEASURED_PENDING_VISUAL_REVIEW')
        for change in ({'all_motion_observed':False},{'all_tree_motion_observed':False},{'sampled_skeletal_motion_observed':False},{'young_roster':None}):
            self.assertEqual(measured_status({**result,'wind':{**result['wind'],**change}}),'FAIL')
        self.assertEqual(measured_status({**result,'wind':None}),'FAIL')
        young={'residual_motion_required':True,'static_count':3215}
        pending={**result,'wind':{**result['wind'],'young_roster':young,'all_tree_motion_observed':False}}
        self.assertEqual(measured_status(pending),'FAIL')
        self.assertEqual(measured_status({**pending,'residual_wind':{'status':'PASS','roster':{**young,'static_count':1},'identity':result['identity'],'source':result['source']}}),'FAIL')
        self.assertEqual(measured_status({**pending,'residual_wind':{'status':'PASS','roster':young,'identity':{'other':'revision'},'source':result['source']}}),'FAIL')
        self.assertEqual(measured_status({**pending,'residual_wind':{'status':'PASS','roster':young,'identity':result['identity'],'source':result['source']}}),'MEASURED_PENDING_VISUAL_REVIEW')
        self.assertEqual(measured_status({**result,'shadow_regressions':{'hardware':[{'site':'Clearing'}]}}),'FAIL')
        self.assertEqual(measured_status({**result,'lighting':[{'status':'FAIL'}]*4}),'FAIL')

if __name__=='__main__':unittest.main()
