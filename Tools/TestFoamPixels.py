"""Offline tests for logged perspective, including non-centred and rolled lenses."""
import math
import unittest

from FoamPixels import images, project


class Projection(unittest.TestCase):
    base=dict(x=10.,y=20.,z=30.,pitch=0.,yaw=0.,fov=90.)

    def test_horizontal_angle_and_distance(self):
        for w,h in ((1280,720),(1440,1080),(2520,1080),(1080,1440)):
            for fov in (30.,74.,90.):
                f=.5*w/math.tan(math.radians(fov*.5))
                e=dict(self.base,width=w,height=h,cx=w/2,cy=h/2,
                       rx=f,ry=0.,ux=0.,uy=-f,fov=fov)
                self.assertEqual(project(e,(110.,30.,35.),w,h),
                                 (round(w/2+f*.1),round(h/2-f*.05)))
                self.assertEqual(project(e,(210.,30.,35.),w,h),
                                 (round(w/2+f*.05),round(h/2-f*.025)))
                self.assertIsNone(project(e,(-90.,20.,30.),w,h))

    def test_rotation_and_off_axis_lens(self):
        e=dict(self.base,width=1280,height=720,cx=603.,cy=323.,
               rx=0.,ry=700.,ux=700.,uy=0.,yaw=90.)
        self.assertEqual(project(e,(0.,120.,50.),1280,720),(743,393))
        with self.assertRaises(ValueError):
            project(e,(0.,120.,50.),720,1280)

    def test_reject_damaged_calibration_and_unknown_legacy_resolution(self):
        for e in (self.base,dict(self.base,cx=800.),
                  dict(self.base,width=1440,height=1080,cx=720.,cy=540.,rx=0.,ry=0.,ux=0.,uy=0.),
                  dict(self.base,fov=float("nan"))):
            with self.assertRaises(ValueError):
                project(e,(110.,20.,30.),1440,1080)
        self.assertEqual(project(self.base,(110.,20.,30.),1628,1062),(814,531))
        with self.assertRaises(ValueError):
            list(images('-FleckProjection\nGENESIS_FOAM_VIEW idle fov=90\nTracing Screenshot "ScreenShot123"'))
