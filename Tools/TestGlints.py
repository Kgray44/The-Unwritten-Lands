import unittest
from CreekRain import drifting, impacts
from CreekFacets import arcs

from DriftingWake import candidate
from Estuary import shade
from Glints import glints
from RillMaterial import surface_code
from Streamers import streamers
from Storm import storm
from TestRillShader import footfalls


class InlandNormals(unittest.TestCase):
    def test_highlight_only(self):
        rings=footfalls()
        base=storm(glints(streamers(candidate(shade(surface_code(rings)),rings),rings),rings),rings)
        source=drifting(impacts(base,rings))
        trial=arcs(source)
        self.assertEqual(trial,arcs(source.replace("\n","\r\n")))
        self.assertIn("Parameters.CameraVector.xy",trial)
        self.assertIn("rim*dot(band",trial)
        # The rim multiplier must not steer neighbouring drops or player wakes.
        def transport(shader,end):
            body=shader.split("float2 axis =",1)[1].split(end,1)[0]
            return [line.strip() for line in body.splitlines()
                    if line.strip() and not line.strip().startswith("//")]
        self.assertEqual(transport(trial,"float facing ="),transport(source,"sparkle +="))
        self.assertEqual(trial.split("axis = .8*axis",1)[1],source.split("axis = .8*axis",1)[1])
        with self.assertRaises(ValueError):
            arcs(source.replace("sparkle +=","sparkle -="))

    def test_travel_keeps_the_current_heading_and_cell_margin(self):
        rings=footfalls()
        base=storm(glints(streamers(candidate(shade(surface_code(rings)),rings),rings),rings),rings)
        source=impacts(base,rings)
        trial=drifting(source)
        self.assertIn("float2(dot(flow,axis),dot(flow,tangent))",trial)
        self.assertIn("float carry = min(1.,min(portion.x,portion.y))",trial)
        self.assertIn("centre-travel*(carry*age)",trial)
        self.assertEqual(source.split("float radius =",1)[1],trial.split("float radius =",1)[1])
        with self.assertRaises(ValueError):
            drifting(source.replace("frac(uv)-centre","0."))
        for x in (.332,.36,.5,.51,.668):
            for y in (.332,.46,.5,.66,.668):
                for dx,dy in ((.3,.01),(-.3,-.1),(-.2,.1),(0.,0.),(0.,-.13)):
                    def room(c,d):
                        return max(0.,.168-(c-.5)*(1 if d>0 else -1))
                    carry=min(1.,room(x,dx)/max(abs(dx),.00001),room(y,dy)/max(abs(dy),.00001))
                    # Both centre and wave radius are affine in age. The
                    # first and last visible endpoints bound the whole path.
                    for age in (0.,.97):
                        a,b=x+age*carry*dx,y+age*carry*dy
                        self.assertGreater(min(a,b,1.-a,1.-b),.036+.242*age+.057)
                        self.assertAlmostEqual((a-x)*dy,(b-y)*dx)
                        self.assertGreaterEqual((a-x)*dx+(b-y)*dy,0.)

    def test_trailing_wave_only(self):
        rings=footfalls()
        base=storm(glints(streamers(candidate(shade(surface_code(rings)),rings),rings),rings),rings)
        trial=impacts(base,rings)
        self.assertEqual(trial,impacts(base.replace("\n","\r\n"),rings))
        self.assertIn("float2(.242,echoSpeed)",trial)
        self.assertIn("band.y *= echoGain*smoothstep(.12,.32,age)",trial)
        self.assertEqual(base.split("float2 wave = radius")[0],trial.split("float echoSpeed =")[0])
        self.assertEqual(base.split("float kick =")[1:],trial.split("float kick =")[1:])
        # Even at maximum width the trailing crest dies inside its own cell.
        self.assertLess(.002+.17*.97+.057,.332)
        with self.assertRaises(ValueError):
            impacts(base+"// artist update",rings)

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
