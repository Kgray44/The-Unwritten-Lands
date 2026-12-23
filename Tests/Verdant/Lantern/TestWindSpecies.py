from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from WindSpecies import names,route,inspect,visual_bounds
PALETTE=Path(__file__).resolve().parents[3]/"Tools/Verdant/Lantern/Palette.json"
class WindSpeciesRoute(unittest.TestCase):
    def test_all_actual_source_variants_have_distinct_six_frame_windows(self):
        n=names(PALETTE); actions=route(PALETTE).split(",")
        self.assertEqual(len(n),21)
        self.assertEqual(sum(x.endswith(":Shot") for x in actions),21*6)
        frames=[int(x.split(":")[0]) for x in actions]
        self.assertEqual(frames,sorted(set(frames)))
        for name in n:self.assertEqual(sum(("LanternWindSpecies_"+name)==x.split()[-1] for x in actions),1)
    def test_exact_native_projection_and_camera_contract(self):
        import json
        expected=[e["package"] for role in ("Alder","Sapling","Spruce","SpruceSapling") for e in json.loads(PALETTE.read_text())["palette"][role]]
        log=[]
        for i,package in enumerate(expected):
            asset=package+"."+package.split("/")[-1]
            pipeline="actual_static_material" if i<17 else "actual_gpu_dynamic_wind"
            log.append(f"LANTERN_WIND_SPECIES asset={asset} material=/Game/BlackAlder/RuntimeWind/test pipeline={pipeline} root=0.0,0.0,0.0 height_cm=2000.0 camera=1.0,2.0,3.0 rotation=0.0,0.0")
            log.append("LANTERN_WIND_CAMERA_VISIBILITY pawn_hidden=1 attached=2 newly_hidden=3 sightline=3")
            for state,speed,amp in (("calm",0,0),("breeze",6.3,1)):
                log.append(f"LANTERN_WIND state={state} speed={speed} amplitude={amp} camera=1,2,3,4,5")
                log.append(f"LANTERN_WIND_PROJECT asset={asset} state={state} root=800,700 top=800,100 left=600,330 right=1000,330 viewport=1600,900 camera=1,2,3,4,5 fov=90.0")
            log.append("LANTERN_WIND_CAMERA_RESTORE restored=3 remaining=0")
        log.append("LANTERN_ROUTE command=LanternLeave ok=1")
        text="\n".join(log)
        with TemporaryDirectory() as d:
            p=Path(d)/"log";p.write_text(text);self.assertEqual(len(inspect(p,PALETTE)["projections"]),42)
            p.write_text(text.replace("pawn_hidden=1","pawn_hidden=0",1))
            with self.assertRaisesRegex(AssertionError,"private camera visibility/restore invalid"):inspect(p,PALETTE)
            p.write_text(text.replace("camera=1,2,3,4,5 fov=90.0","camera=1,2,3,4,6 fov=90.0",1))
            with self.assertRaisesRegex(AssertionError,"camera position drift"):inspect(p,PALETTE)
    def test_actual_visual_occluder_roster_must_be_explicit(self):
        r=[("/Game/A",),("/Game/B",)]
        log="LANTERN_WIND_VISUAL_BOUNDS asset=/Game/A blocked=0 checks=5 occluders=12\nLANTERN_WIND_VISUAL_BOUNDS asset=/Game/B blocked=2 checks=5 occluders=12"
        self.assertEqual([x["blocked"] for x in visual_bounds(log,r,required=True)],[0,2])
        with self.assertRaises(AssertionError):visual_bounds(log.replace("checks=5","checks=4"),r,required=True)
        with self.assertRaises(AssertionError):visual_bounds("",r,required=True)
    def test_missing_source_species_not_pass(self):
        with TemporaryDirectory() as d:
            p=Path(d)/"log";p.write_text("LANTERN_ROUTE command=LanternLeave ok=1")
            with self.assertRaisesRegex(AssertionError,"Expected 21 source specimens, observed 0"):inspect(p,PALETTE)
if __name__=="__main__":unittest.main()
