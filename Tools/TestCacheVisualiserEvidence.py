import unittest
import CacheVisualiserEvidence as C
def fixture(hw,carrier):
    rows=[]
    for site in C.SITES:
        v=12851;z=8922 if carrier else 0
        counts=(1,hw,v,0,v if hw else 0,v,v,z,z,z,z,z,z,z,z,z,z,0)
        rows.append("LANTERN_CACHE_SITE name="+site+" "+" ".join(f"{k}={n}" for k,n in zip(C.COUNTS,counts)))
        rows.append(f"LANTERN_SITE name={site} twin=1 xyz=1.0,2.0,3.0 camera=0.0,1.0 FOV=90.0")
        rows.extend(f"LANTERN_CACHE_VIEW frame={100+i*24} visualizer={m} hw={hw} hit=0 viz_hit=0 override=0 gi=1 fog={f} volume={f}" for i,(m,f) in enumerate(C.STATES))
    if carrier:rows.append("LANTERN_SW_DF_CARRIER source=/Game/Tree.Tree asset=/Game/Foundry/LanternRTProxy/SM_RT_Tree.SM_RT_Tree count=8922 poses=12345678 valid_df=1 source_bounds=correct")
    return "\n".join(rows)
class NativeState(unittest.TestCase):
    def test_route_is_strictly_ordered(self):
        route,end=C.route();f=[int(r.split(":")[0]) for r in route.split(",")]
        self.assertEqual(f,sorted(set(f)));self.assertEqual(end,f[-1]);self.assertEqual(route.count(":Shot"),12)
    def test_actual_modes_and_carrier(self):
        for hw,carrier in ((0,False),(1,False),(0,True)):
            self.assertEqual(set(C.actual_rows(fixture(hw,carrier),hw,carrier)["sites"]),set(C.SITES))
        for invalid in ("exact_no_rt=8921","exact_df=0","exact_hidden=0","exact_no_hidden_shadow=0","visible_direct=0"):
            good=fixture(0,True)
            key=invalid.split("=")[0]
            import re
            bad=re.sub(r"\b"+key+r"=\d+",invalid,good,count=1)
            with self.assertRaises(ValueError):C.actual_rows(bad,0,True)
        for a,b in (("hit=0","hit=1"),("viz_hit=0","viz_hit=1"),("override=0","override=3"),("visualizer=12","visualizer=9")):
            with self.assertRaises(ValueError):C.actual_rows(fixture(1,False).replace(a,b,1),1,False)
    def test_transport_explicit_visibility_and_sky(self):
        raw=fixture(0,True)
        for site in C.SITES:
            # Main pass capability implies depth capability; explicit depth
            # disabled and hidden actual draw is the required combination.
            a=f"LANTERN_SITE name={site}"
            i=raw.index(a)
            raw=raw[:i]+f"LANTERN_CACHE_EXPLICIT name={site} depth_capability=8922 explicit_depth_off=8922 no_custom_depth=8922 actual_cards=8922 card_instances=107064\n"+raw[i:]
            i=raw.index(a); raw=raw[:i]+f"LANTERN_CACHE_SKY name={site} intensity=1.0 indirect=1.0 realtime=0 shadow=1 effective_realtime=0 processed_texture=1\n"+raw[i:]
            i=raw.index("\n",raw.index(a))
            raw=raw[:i]+ "\nLANTERN_CACHE_EXPOSURE frame=100 visualizer=0 fog=0 quality=0 pre=43.75 last_exposure=1 adaptive_shadow=1 show_eye=0 bias=0 physical=0 aperture=2.8 shutter=60 iso=100\nLANTERN_CACHE_EXPOSURE frame=124 visualizer=0 fog=0 quality=0 pre=43.75 last_exposure=1 adaptive_shadow=1 show_eye=0 bias=0 physical=0 aperture=2.8 shutter=60 iso=100"+raw[i:]
        raw+="\nLANTERN_SKY_SNAPSHOT start realtime=0 source=0\nLANTERN_SKY_SNAPSHOT sampled_dc=1.1,0.9,0.8 processed=1\nLANTERN_SKY_SNAPSHOT restored=1"
        r=C.actual_rows(raw,0,True,transport=True,snapshot=True)
        self.assertTrue(r["sky_snapshot"]["nonzero"])
        self.assertEqual(r["actual_explicit_visibility_and_cards"]["Dense"]["depth_capability"],8922)
        self.assertTrue(r["exposure"]["Dense"]["stable"])
        for wrong in ("explicit_depth_off=0","no_custom_depth=0","effective_realtime=1","quality=2"):
            key=wrong.split("=")[0]
            import re
            with self.assertRaises(ValueError): C.actual_rows(re.sub(r"\b"+key+r"=\d+",wrong,raw,count=1),0,True,transport=True,snapshot=True)
        # Missing card representation is reported, not quietly treated as
        # full coverage; retain actual SDF+visibility enrollment evidence.
        import re
        r=C.actual_rows(re.sub(r"actual_cards=\d+","actual_cards=0",raw),0,True,transport=True,snapshot=True)
        self.assertEqual(r["actual_explicit_visibility_and_cards"]["Dense"]["actual_cards"],0)
    def test_snapshot_route_has_distinct_restore(self):
        route,end=C.route(True);f=[int(r.split(":")[0]) for r in route.split(",")]
        self.assertEqual(f,sorted(set(f)));self.assertEqual(end,f[-1])
        self.assertEqual(route.count("LanternSkyCaptureStart"),1)
        self.assertEqual(route.count("LanternSkyCaptureRead"),1)
        self.assertEqual(route.count("LanternSkyCaptureRestore"),1)
if __name__=="__main__":unittest.main()
