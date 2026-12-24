"""Fast source-only negative tests of the real capture admission logic."""
import unittest
from LivingGroundWitness import paired_context,measured_status,ground_return,framed_contacts,matching_normal_companion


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

    def test_actual_ground_return_not_current_camera(self):
        raw="LANTERN_GROUND_ANCHOR state=record xyz=0.000,0.000,1275.315\nLANTERN_GROUND_ANCHOR state=return xyz=0.000,0.000,1275.315 delta_cm=0.000000"
        self.assertTrue(ground_return(raw)["same_world_anchor"])
        with self.assertRaises(AssertionError):ground_return(raw.replace("return xyz=0.000,0.000,1275.315","return xyz=-23200.000,0.000,9171.150"))
    def test_full_framed_actual_contact_and_shadow_isolation(self):
        src="asset.Tree"
        raw="\n".join(f"LANTERN_WIND_FRAME_BOUNDS asset={src} state={s} box=100,100,1500,800 full=1\nLANTERN_WIND_CONTACT_POINTS asset={src} state={s} points=500,700;520,700\nLANTERN_WIND_SHADOW_ISOLATION asset={src} state={s} dynamic=0 same_source_pose=1" for s in ("calm","breeze"))+"\nLANTERN_WIND_SHADOW_RESTORE dynamic=1"
        self.assertEqual(len(framed_contacts(raw,[(src,)])[src]),2)
        for damaged in (raw.replace("full=1","full=0",1),raw.replace("dynamic=0","dynamic=1",1),raw.replace("same_source_pose=1","same_source_pose=0",1),raw.replace("points=500,700;520,700","points=500,701;520,700",1),raw.replace("RESTORE dynamic=1","RESTORE dynamic=0")):
            with self.assertRaises(AssertionError):framed_contacts(damaged,[(src,)])
    def test_normal_companion_exact_source_and_projection(self):
        src="asset.Tree"
        rows=[f"LANTERN_WIND_SPECIES asset={src} material=mat pipeline=actual_gpu_dynamic_wind root=0,0,0 height_cm=100 camera=1,2,3 rotation=0,0"]
        for state,speed,amplitude in (("calm",0,0),("breeze",6,1)):
            rows.extend((f"LANTERN_WIND_PROJECT asset={src} state={state} root=800,700 top=800,300 left=600,400 right=1000,400 viewport=1600,900 camera=1,2,3,4,5 fov=90",
                         f"LANTERN_WIND_FRAME_BOUNDS asset={src} state={state} box=100,100,1500,800 full=1",
                         f"LANTERN_WIND_CONTACT_POINTS asset={src} state={state} points=none",
                         f"LANTERN_WIND_SHADOW_ISOLATION asset={src} state={state} dynamic=0 same_source_pose=1",
                         f"LANTERN_WIND state={state} speed={speed} amplitude={amplitude} camera=1,2,3,4,5"))
        rows+=["LANTERN_WIND_SHADOW_RESTORE dynamic=1","LANTERN_ROUTE command=LanternLeave ok=1"]
        isolated="\n".join(rows)
        normal=isolated.replace("LANTERN_WIND_SHADOW_ISOLATION","LANTERN_WIND_NORMAL_CONTEXT").replace("dynamic=0","dynamic=1").replace("LANTERN_WIND_SHADOW_RESTORE dynamic=1\n","")
        self.assertTrue(matching_normal_companion(isolated,normal,[None]*6,["Tree"])["normal_dynamic_shadows"])
        with self.assertRaises(AssertionError):matching_normal_companion(isolated,normal.replace("camera=1,2,3,4,5 fov","camera=1,2,4,4,5 fov"),[None]*6,["Tree"])
        with self.assertRaises(AssertionError):matching_normal_companion(isolated,normal.replace("dynamic=1","dynamic=0"),[None]*6,["Tree"])
if __name__=='__main__':unittest.main()
