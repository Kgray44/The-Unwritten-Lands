from pathlib import Path
import unittest

from RiverMouth import broken_lace,contact_foam,creek_light,foam,surface
from RiverMouth import ring_clearance,ring_fade,river_motion
from Swash import motion
from WaterContact import block_for,contact,updated,clear_film


class TestRiverMouth(unittest.TestCase):
    def test_shared_displacement(self):
        root=Path(__file__).resolve().parents[1]/"Content/UnwrittenLands/Environment"
        for creek,base,dest in [(True,"M_CreekFacets","M_RiverOutlet"),(False,"M_Lace","M_RiverSurf")]:
            with self.subTest(asset=dest):
                data=(root/(base+".uasset")).read_bytes().replace(b"\r",b"")
                result=(root/(dest+".uasset")).read_bytes().replace(b"\r",b"")
                if any(d.startswith(b"version https://git-lfs") for d in (data,result)):
                    self.skipTest("Need the hydrated water materials")
                pivot=data.index(motion().encode())
                code=data[data.rindex(b"\0",0,pivot)+1:data.index(b"\0",pivot)].decode()
                expected=surface(code,creek)
                if creek:
                    vertex=ring_clearance(expected)
                    self.assertLess(vertex.index("RingClearance=1."),vertex.index("return"))
                    self.assertEqual(vertex.count("RingClearance="),2)
                    self.assertEqual(vertex.count("sin("),expected.count("sin("))
                    self.assertIn("z+shift-swashZ",vertex)
                    self.assertEqual(vertex[vertex.index("float rise="):vertex.index("    if (RiverJet.b>.00001)")].strip(),
                                     expected[:expected.index("return float3(0.,0.,100.*shift);")].strip())
                    with self.assertRaises(ValueError):
                        ring_clearance(vertex)
                    expected=vertex
                self.assertIn("spread=.45*smoothstep(.233,.387,Rate)",expected)
                self.assertEqual(result.count(expected.encode()),1)

    def test_tidal_film_preserves_impacts(self):
        path=Path(__file__).resolve().parents[1]/"Content/UnwrittenLands/Environment/M_CreekFacets.uasset"
        data=path.read_bytes()
        if data.startswith(b"version https://git-lfs"):
            self.skipTest("Need the hydrated creek material")
        marker="float rain = saturate(RainIntensity);"
        pivot=data.index(marker.encode())
        source=data[data.rindex(b"\0",0,pivot)+1:data.index(b"\0",pivot)].decode().replace("\r","")
        code=creek_light(source)
        before=source[source.index(marker):source.index("float3 normal =")]
        self.assertIn(before,code)
        self.assertIn("step(.00001,RiverJet.b)",code)
        self.assertIn("float2 area = AreaUV.xy",code)
        self.assertIn("(1.+.2*Runoff)*(1.+.125*Runoff*area.y)/(1.+Runoff*area.x)",code)
        self.assertIn("(VertexData.rg-.5)*4.*wetScale",code)
        self.assertIn("smoothstep(-.60,-.04,ChannelUV.x)",code)
        self.assertGreater(code.index("OutletGradeBlend"),code.index(marker))
        self.assertIn("baseRough+.34*foam+.061*rain-.093*sparkle",code)
        self.assertIn(source[source.index("SurfaceOpacity ="):],code)
        with self.assertRaises(ValueError):
            creek_light(code)
        shade=ring_fade(code)
        start=shade.index("// Retain the storm exposure")
        end=shade.index("[branch] if (drops>.001)")
        self.assertEqual(shade[:start]+shade[end:],code)
        self.assertIn(".18*fwidth(RingClearance)/max(.001,footprint),.012,.088",shade[start:end])
        self.assertIn("smoothstep(-.003,ringLip,RingClearance)",shade[start:end])
        self.assertIn("saturate(OutletRingFade)",shade[start:end])
        with self.assertRaises(ValueError):
            ring_fade(shade)
        dest=path.with_name("M_RiverOutlet.uasset").read_bytes()
        if dest.startswith(b"version https://git-lfs"):
            self.skipTest("Need the hydrated river outlet")
        shade=river_motion(shade)
        self.assertLess(shade.index("area.y=saturate(area.y)"),shade.index("float wetScale"))
        self.assertIn("float boil=rockHit",shade)
        self.assertIn("float echo=",shade)
        with self.assertRaises(ValueError):
            river_motion(shade)
        self.assertNotIn("loop.x*loop.y",shade)
        self.assertIn(".86*flecks+.64*traces",shade)
        current=contact(shade,True)
        gain="lerp(.4664,1.,smoothstep(.55,1.65,pace))*"
        self.assertEqual(current.count(gain),1)
        self.assertNotIn(gain,block_for(False))
        previous=current.replace(gain,"")
        self.assertEqual(updated("M_RiverOutlet",previous),current)
        for other in (previous+" ",current):
            with self.assertRaises(ValueError):
                updated("M_RiverOutlet",other)
        film=clear_film(current)
        self.assertEqual(film.replace("*saturate(ClearFilmDiffuse)",""),current)
        with self.assertRaises(ValueError):
            clear_film(current+" ")
        self.assertEqual(dest.replace(b"\r",b"").count(film.encode()),1)

    def test_local_foam(self):
        marker="float foam = saturate(FoamStrength*(shoreFoam + offshoreFoam));"
        source="float shoreFoam=1.;\n"+marker+"\nreturn foam;"
        old=foam(source,False)
        new=foam(source)
        before,after=new.split("    float shearMask=")
        added,tail=after.split("}\n"+marker)
        self.assertIn("RiverJet.b>0.",before)
        self.assertIn("jet)*closeDetail",added)
        self.assertNotIn("fwidth",added)
        self.assertNotIn("offshoreFoam",added)
        self.assertEqual(before.rstrip()+"\n}\n"+marker+tail,old)

    def test_native_inputs(self):
        # Inspect the existing uncompressed custom node on the UE 5.9
        # parent. The editor remains the only writer of binary assets.
        path=Path(__file__).resolve().parents[1]/"Content/UnwrittenLands/Environment/M_Lace.uasset"
        data=path.read_bytes()
        if data.startswith(b"version https://git-lfs"):
            self.skipTest("Need the hydrated UE material")
        pivot=data.index(b"float foam = saturate(FoamStrength*")
        raw=data[data.rindex(b"\0",0,pivot)+1:data.index(b"\0",pivot)]
        source=raw.decode().replace("\r","")
        for name in ("whiteEdge","wfShiver","patches","closeDetail"):
            self.assertIn(name,source)
        for name in ("shearMask","jetWhite","streakField","float gaps="):
            self.assertNotIn(name,source)
        generated=foam(source)
        self.assertEqual(generated.count("float jetWhite="),1)
        trial=broken_lace(generated)
        start=trial.index("\n// Short streaks in the outflow")
        end=trial.index("\n}",start)+2
        self.assertEqual(trial[:start]+trial[end:],generated)
        for name in ("patches.z-patches.x","*nearby*","saturate(gale)","RiverJet.b>.00001","-t*.48"):
            self.assertIn(name,trial[start:end])
        branch=trial.index("[branch]",start)
        for name in ("fwidth","ddx","ddy","sin(","cos(","Texture"):
            self.assertNotIn(name,trial[branch:end])
        with self.assertRaises(ValueError):
            broken_lace(trial)
        joined=contact_foam(trial)
        start=joined.index("\n// BeachUV.y is zero")
        end=joined.index("\n}",start)+2
        self.assertEqual(joined[:start]+joined[end:],trial)
        self.assertLess(end,joined.index("float rainRough"))
        self.assertLess(end,joined.index("float wetDetail"))
        for name in ("BeachUV.y>1.","DisplacedCm.z-PositionCm.z","RiverMouth.b","saturate(OutletFoamJoin)"):
            self.assertIn(name,joined[start:end])
        with self.assertRaises(ValueError):
            contact_foam(joined)
        dest=path.with_name("M_RiverSurf.uasset").read_bytes()
        if dest.startswith(b"version https://git-lfs"):
            self.skipTest("Need the hydrated outlet material")
        self.assertEqual(dest.replace(b"\r",b"").count(contact(joined,False).encode()),1)
