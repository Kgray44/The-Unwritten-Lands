"""Synthetic evidence parser/image checks; no actual native launch."""
import tempfile
import unittest
from pathlib import Path
from PIL import Image
import LanternLightingQualification as Q

class LightingTest(unittest.TestCase):
    def test_independent_ray_sun_and_indirect_modes(self):
        job={"ray_split_diagnostic":True,"ray_roster_matched_diagnostic":True}
        self.assertEqual(Q.render_mode(job,"TwinSplitSWSun",1,True),(1,0,1))
        self.assertEqual(Q.render_mode(job,"TwinSplitHWVSM",1,True),(1,1,0))
        with self.assertRaises(ValueError):Q.render_mode({},"TwinSplitHWVSM",1,True)
        rows="\n".join(f"LANTERN_RT_SPLIT_SITE name={n} master=1 lumen=0 sun=1 lights=1 fog=0" for n in Q.SITES)
        self.assertTrue(Q.mode_sites_attested(rows,"TwinSplitSWSun",(1,0,1)))
        self.assertFalse(Q.mode_sites_attested(rows,"TwinSplitHWVSM",(1,1,0)))
    def test_no_fog_diagnostic_preserves_the_same_split_and_proves_actual_modes(self):
        job={"ray_split_diagnostic":True,"ray_roster_matched_diagnostic":True}
        arm="TwinSplitHWSunNoFog"
        self.assertEqual(Q.render_mode(job,arm,1,True),(1,1,1))
        self.assertEqual(Q.surface_console(arm),",r.Fog 0,r.VolumetricFog 0")
        self.assertEqual(Q.surface_console("TwinSplitHWSunRayFog"),"")
        self.assertEqual(Q.fog_state("TwinSplitHWSunRayFog"),(1,1))
        self.assertEqual(Q.fog_state("TwinSplitHWSun"),(0,1))
        rows="\n".join(f"LANTERN_RT_SURFACE_SITE name={n} fog=0 volume=0 injection=0 hit=0 allowed=1 force_opaque=0" for n in Q.SITES)
        self.assertTrue(Q.surface_sites_attested(rows,arm))
        self.assertFalse(Q.surface_sites_attested(rows.replace("volume=0","volume=1",1),arm))
        self.assertFalse(Q.surface_sites_attested(rows,"TwinSplitHWSun"))
        self.assertFalse(Q.surface_sites_attested(rows,"TwinSplitHWSunRayFog"))
        hit="TwinSplitHWVSMHitNoFog"
        self.assertFalse(Q.surface_sites_attested(rows,hit))
        actual="\n".join(line.replace("hit=0","hit=1")+f"\nLANTERN_SITE name={n} twin=1\nLANTERN_RT_SURFACE_VIEW frame=999 mode=1 override=0 raygen=1 gi=1" for n,line in zip(Q.SITES,rows.splitlines()))
        self.assertTrue(Q.surface_sites_attested(actual,hit))
        self.assertFalse(Q.surface_sites_attested(actual.replace("override=0","override=1",1),hit))
        self.assertFalse(Q.surface_sites_attested(actual.replace("raygen=1","raygen=0",1),hit))
        self.assertFalse(Q.surface_sites_attested(actual.replace("gi=1","gi=0",1),hit))
        self.assertFalse(Q.surface_sites_attested(rows.replace("hit=0","hit=1").replace("force_opaque=0","force_opaque=1"),hit))
        self.assertIn("LightingMode 1",Q.surface_console(hit))
        self.assertIn("ForceOpaque 0",Q.surface_console(hit))
        self.assertEqual(Q.fog_state("TwinSplitHWVSMHit"),(0,1))
        self.assertNotIn("r.Fog 0",Q.surface_console("TwinSplitHWVSMHit"))
        rayrows=rows.replace("fog=0 volume=0 injection=0","fog=1 volume=1 injection=1")
        self.assertTrue(Q.surface_sites_attested(rayrows,"TwinSplitHWSunRayFog"))
        self.assertFalse(Q.surface_sites_attested(rayrows+"\n"+rayrows.splitlines()[0],"TwinSplitHWSunRayFog"))
        mode="\n".join(f"LANTERN_RT_SPLIT_SITE name={n} master=1 lumen=1 sun=1 lights=1 fog=1" for n in Q.SITES)
        self.assertTrue(Q.mode_sites_attested(mode,"TwinSplitHWSunRayFog",(1,1,1)))
        self.assertFalse(Q.mode_sites_attested(mode,"TwinSplitHWSun",(1,1,1)))
        with self.assertRaises(ValueError):Q.render_mode({},arm,1,True)

    def test_exact_proxy_requires_cohort_and_fresh_receipt(self):
        arm="TwinMatureRayIsolation"
        job={"ray_exact_proxy_diagnostic":True,"ray_cohort_diagnostic":True,"lantern_private":{"exact_proxy_trial":{"nodes":5712}}}
        self.assertEqual(Q.exact_proxy_args(job,arm,True,1),["-LanternRTExactStaticProxy"])
        with self.assertRaises(ValueError):Q.exact_proxy_args(job,"TwinYoungRayIsolation",True,1)
        with self.assertRaises(ValueError):Q.exact_proxy_args({"ray_exact_proxy_diagnostic":True},arm,True,1)
        rows="\n".join(f"LANTERN_RT_EXACT_PROXY_SITE name={n} count=8922 ray=8922 no_raster=8922 indirect=8922 missing=0 lumen_scene=8922 representation=8922 hidden_mature=0 card_main=8922 hidden_indirect=8922" for n in Q.SITES)
        self.assertTrue(Q.exact_proxy_attested(rows,True))
        self.assertFalse(Q.exact_proxy_attested(rows.replace("no_raster=8922","no_raster=0"),True))
        self.assertFalse(Q.exact_proxy_attested(rows.replace("ray=8922","ray=8921"),True))
        self.assertFalse(Q.exact_proxy_attested(rows,False))
    def test_regular_skin_trial_is_scope_bound_and_counts_actual_registered_stems(self):
        scope={"ray_roster_matched_diagnostic":True,"ray_regular_skin_diagnostic":True}
        self.assertEqual(Q.regular_skin_args(scope,"TwinRegularSkinHardware",True,1),["-LanternRTRegularSkinTrial"])
        self.assertEqual(Q.regular_skin_args(scope,"ControlHardware",False,1),[])
        with self.assertRaises(ValueError):Q.regular_skin_args({},"TwinRegularSkinHardware",True,1)
        with self.assertRaises(ValueError):Q.regular_skin_args(scope,"TwinRegularSkinHardware",True,0)
        leaf="/Game/Megaplant_Library/Tree_Norway_Spruce/Tree_Norway_Spruce_01/Tree_Norway_Spruce_01_A.Tree_Norway_Spruce_01_A"
        draw=f"LANTERN_DRAW form=101 mesh={leaf} count=8922"
        witness=f"LANTERN_RT_REGULAR_SKIN form=101 mesh={leaf} count=8922 registered=1 force_non_nanite=1 provider=1"
        self.assertFalse(Q.regular_skin_attested(draw+"\n"+witness,True))
        young=f"LANTERN_UNDERWOOD role=spruce_sapling mesh={leaf} count=3929 scale=1"
        young_proxy=f"LANTERN_RT_REGULAR_YOUNG role=spruce_sapling mesh={leaf} count=3929 registered=1 force_non_nanite=1 provider=1"
        full="\n".join((draw,witness,young,young_proxy))
        self.assertTrue(Q.regular_skin_attested(full,True))
        self.assertFalse(Q.regular_skin_attested(full.replace("count=3929 registered=1","count=3928 registered=1"),True))
        self.assertFalse(Q.regular_skin_attested(draw,True))
        self.assertFalse(Q.regular_skin_attested(draw+"\n"+witness.replace("force_non_nanite=1","force_non_nanite=0"),True))
        self.assertFalse(Q.regular_skin_attested(draw+"\n"+witness.replace("count=8922","count=8921"),True))
        self.assertFalse(Q.regular_skin_attested(draw+"\n"+witness,False))
        self.assertTrue(Q.regular_skin_attested(draw,False))
    def test_regular_skin_trial_reads_actual_proxy_at_every_site(self):
        lines=[f"LANTERN_RT_REGULAR_SITE name={x} total=12851 regular=12851 nanite=0 missing=0" for x in Q.SITES]
        self.assertTrue(Q.regular_proxy_sites_attested("\n".join(lines),True))
        self.assertFalse(Q.regular_proxy_sites_attested("\n".join(lines[:-1]),True))
        self.assertFalse(Q.regular_proxy_sites_attested("\n".join(lines).replace("regular=12851 nanite=0","regular=8922 nanite=3929",1),True))
        self.assertFalse(Q.regular_proxy_sites_attested("\n".join(lines),False))
        self.assertTrue(Q.regular_proxy_sites_attested("",False))
    def test_cohort_isolation_preserves_raster_and_requires_actual_proxy_readback(self):
        scope={"ray_roster_matched_diagnostic":True,"ray_cohort_diagnostic":True}
        self.assertEqual(Q.cohort_args(scope,"TwinYoungRayIsolation",True,1),["-LanternRTIsolateYoung"])
        self.assertEqual(Q.cohort_args(scope,"TwinMatureRayIsolation",True,1),["-LanternRTIsolateMature"])
        self.assertEqual(Q.cohort_args(scope,"ControlHardware",False,1),[])
        with self.assertRaises(ValueError):Q.cohort_args({},"TwinYoungRayIsolation",True,1)
        lines=[f"LANTERN_RT_COHORT_SITE name={x} mature=8922 young=3929 nanite=12851 missing=0 rt_mature=8922 rt_young=0 global_rt=1" for x in Q.SITES]
        self.assertTrue(Q.cohort_attested("\n".join(lines),"TwinYoungRayIsolation"))
        self.assertFalse(Q.cohort_attested("\n".join(lines),"TwinMatureRayIsolation"))
        self.assertFalse(Q.cohort_attested("\n".join(lines[:-1]),"TwinYoungRayIsolation"))
        self.assertFalse(Q.cohort_attested("\n".join(lines).replace("nanite=12851","nanite=12850",1),"TwinYoungRayIsolation"))
        self.assertFalse(Q.cohort_attested("\n".join(lines).replace(" global_rt=1"," global_rt=2",1),"TwinYoungRayIsolation"))
    def test_routes_and_private_config(self):
        a,end=Q.route(False);b,again=Q.route(True)
        self.assertEqual(end,again)
        self.assertEqual(a.replace("LanternControl","LanternTwin"),b)
        self.assertEqual(a.count(":Shot"),7)
        self.assertIn("Hardware=1",Q.config(1,23));self.assertIn("Shelter=23",Q.config(1,23))
        self.assertIn("Hardware=0",Q.config(0,0));self.assertIn("Sun=0",Q.config(1,23))
        # UE5.9 wipes custom user config on missing serialized Version.
        self.assertIn("[/Script/Engine.GameUserSettings]\nVersion=5\n",Q.config(1,23))
        self.assertIn("LastUserConfirmedResolutionSizeX=1600",Q.config(1,23))
    def test_streamed_meadow_must_attest_every_draw(self):
        base="/Game/Foundry/Scans/Grass/Variant"
        material="/Game/Foundry/RuntimeFoliage/MI_LanternGrassOpaque.MI_LanternGrassOpaque"
        lines=[]
        for i in range(17):
            mesh=f"{base}{i}.Variant{i}"
            lines.extend((f"LANTERN_MEADOW tile={i},0 mesh={mesh} count=5",
                          f"LANTERN_MEADOW_MATERIAL tile={i},0 mesh={mesh} correct=1 material={material} actual_blend=0 two_sided=1"))
        log="\n".join(lines)
        self.assertTrue(Q.meadow_materials_attested(log))
        self.assertFalse(Q.meadow_materials_attested("\n".join(lines[:-1])))
        self.assertFalse(Q.meadow_materials_attested(log.replace("actual_blend=0","actual_blend=2",1)))
        self.assertFalse(Q.meadow_materials_attested(log+"\n"+lines[0]))
        self.assertFalse(Q.meadow_materials_attested(log+"\nLANTERN_GAP meadow_material tile=0,0"))
        self.assertFalse(Q.meadow_materials_attested("\n".join(lines[:-2])))
    def test_actual_scene_samples_preserve_source_frame(self):
        log="""LANTERN_SCENE_LINEAR frame=1 pre=1 eye=0,0,0 aim=0,0,1 left=1,2,3 right=2,3,4
LANTERN_SITE name=Ground twin=1
LANTERN_SCENE_LINEAR frame=2 pre=2 eye=1,2,3 aim=0,0,1 left=.1,.2,.3 right=.4,.5,.6
LANTERN_SCENE_LINEAR frame=3 pre=NaN eye=1,2,3 aim=0,0,1 left=.1,.2,.3 right=.4,.5,.6
LANTERN_SITE name=Dense twin=1
"""
        samples=Q.read_scene_samples(log)
        self.assertEqual(set(samples),{"Ground"})
        self.assertEqual(samples["Ground"]["pre_exposure"],2.)
        self.assertEqual(samples["Ground"]["left_scene_rgb"],(.1,.2,.3))
        self.assertEqual(samples["Ground"]["frame"],2)
    def test_live_litter_binding_required_for_organic_finish(self):
        valid="LANTERN_LITTER_BOUND native=1 digest=845b1ddb snapshot=7a44f0a524e30890"
        self.assertTrue(Q.native_litter_binding_attested(valid,True,True))
        self.assertFalse(Q.native_litter_binding_attested("",True,True))
        self.assertFalse(Q.native_litter_binding_attested(valid.replace("native=1","native=0"),True,True))
        self.assertFalse(Q.native_litter_binding_attested(valid.replace("845b1ddb","deadbeef"),True,True))
        self.assertFalse(Q.native_litter_binding_attested(valid.replace("7a44f0a524e30890","0"),True,True))
        self.assertFalse(Q.native_litter_binding_attested(valid,False,False))
        self.assertTrue(Q.native_litter_binding_attested("",False,False))
        self.assertTrue(Q.native_litter_binding_attested("",True,False))
    def test_camera_and_ground_location_match(self):
        site={x:("1,2,3","0,0","83") for x in Q.SITES}
        self.assertTrue(Q.same_sites(site,site))
        bad=dict(site);bad["Dense"]=("3,5,8","0,0","83")
        self.assertFalse(Q.same_sites(site,bad))
    def test_material_lighting_regression_across_all_sites(self):
        self.assertIn(("ControlHardware",False,1,0),Q.ARMS)
        def rows(black,median):
            return {s:{"stats":{"black_fraction":black,"luma_p50":median}} for s in Q.SITES}
        control=rows(.087,.172);healthy=rows(.034,.302);broken=rows(.034,.302)
        broken["Clearing"]={"stats":{"black_fraction":.774,"luma_p50":.004}}
        self.assertEqual(Q.severe_shadow_regressions(control,healthy),[])
        failures=Q.severe_shadow_regressions(control,broken)
        self.assertEqual([r["site"] for r in failures],["Clearing"])
        self.assertAlmostEqual(failures[0]["black_fraction_delta"],.687)
        # Ordinary dark forest remains allowed, severe EXTRA clipping does not.
        self.assertEqual(Q.severe_shadow_regressions(rows(.80,.01),rows(.81,.01)),[])
        with self.assertRaises(ValueError):Q.severe_shadow_regressions(control,{"Ground":healthy["Ground"]})
        with self.assertRaises(ValueError):Q.severe_shadow_regressions(control,rows(float("nan"),.2))

    def test_severe_white_gray_black_rejected(self):
        with tempfile.TemporaryDirectory() as d:
            f=Path(d)/"test.png"
            for rgb,wanted in (((100,72,44),True),((235,235,235),False),((0,0,0),False)):
                Image.new("RGB",(1600,900),rgb).save(f)
                self.assertEqual(Q.actual_pixels_supported({"Ground":{"stats":Q.image_stats(f,"Ground")}}),wanted)
if __name__=="__main__":unittest.main()
