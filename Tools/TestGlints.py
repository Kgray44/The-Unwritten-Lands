import unittest

from DriftingWake import candidate
from Estuary import shade
from Glints import glints
from RillMaterial import surface_code
from Streamers import streamers
from Storm import storm
from TestRillShader import footfalls


class InlandNormals(unittest.TestCase):
    def test_isolate_normal_source(self):
        rings=footfalls()
        base=streamers(candidate(shade(surface_code(rings)),rings),rings)
        trial=glints(base,rings)
        self.assertTrue(trial.startswith(base.split("SurfaceNormal =")[0]))
        self.assertEqual(trial.split("SurfaceNormal =")[1],base.split("SurfaceNormal =")[1])
        self.assertIn("smoothstep(.69,1.45,-ChannelUV.x)",trial)
        self.assertIn("lerp(normal,inlandNormal,inland)",trial)
        self.assertEqual(trial,glints(base.replace("\n","\r\n"),rings))
        with self.assertRaises(ValueError):
            glints(base+"// artist update",rings)

    def test_only_wet_reflection_changes(self):
        rings=footfalls()
        base=glints(streamers(candidate(shade(surface_code(rings)),rings),rings),rings)
        trial=storm(base,rings)
        self.assertNotEqual(base,trial)
        self.assertEqual(base,trial.replace("\nStormSpecular = DrySpecular*(1.-saturate(RainScatter)*rain);",""))
        self.assertEqual(trial,storm(base.replace("\n","\r\n"),rings))
        with self.assertRaises(ValueError):
            storm(base+"// artist update",rings)
