import tempfile,unittest,zlib,struct
from pathlib import Path
from GroundAccentMotionEvidence import inspect_motion,TARGETS,ARMS
def png(path):
    def chunk(tag,data):return struct.pack(">I",len(data))+tag+data+struct.pack(">I",zlib.crc32(tag+data)&0xffffffff)
    w,h=2560,1600;line=b"\0"+bytes((70,105,60))*w
    path.write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",w,h,8,2,0,0,0))+chunk(b"IDAT",zlib.compress(line*h))+chunk(b"IEND",b""))
class MotionTests(unittest.TestCase):
    def test_repeated_actual_controls_parser_only(self):
        with tempfile.TemporaryDirectory(dir=Path(__file__).resolve().parent) as tmp:
            profile=Path(tmp);folder=profile/"Saved/Screenshots";folder.mkdir(parents=True)
            lines=[];frame=0;light="10,20,0,1000,5000,1,0.01,1200,1,0,0,0,0"
            for n,(identity,role,xy) in TARGETS.items():
                lines += [f"STUDIO_GROUND_MACRO_SEAT target={n} id={identity} root_xy_m={xy[0]:.5f},{xy[1]:.5f} seat_xy_m={xy[0]+1.1:.5f},{xy[1]:.5f} diagnostic_relocation=1",f"STUDIO_COVERAGE_ITEM scene={n} role={role} variant=1 id={identity} source=/Game/Real.Asset heel_cm=V(X=1, Y=1, Z=1) floor_cm=V(X=1, Y=1, Z=1) burial_cm=1.0 error_cm=0.0 mesh_collision=0 proxy_collision=0 rooted=1 wpo=1 native=1",f"STUDIO_GROUND_MACRO_TEXTURES target={n} material=/Game/Real.Material exact_sources=3 full_2k=3 resident=1"]
                lines.extend([f"STUDIO_GROUND_MOTION_FOV target={n} original=0 requested=65 persistent_write=0",f"STUDIO_GROUND_MOTION_CROUCH_ADMITTED target={n} attempt=0 actual_fov=65.0000 before_wind=1"])
                for phase in ARMS+("Stand",):
                    wind="0.000000,0.000000" if phase.startswith("Calm") else "6.000000,2.000000";gust=0 if phase.startswith("Calm") else .5
                    if phase!="Stand":lines.append(f"STUDIO_GROUND_MOTION_ARM target={n} phase={phase} requested={wind} actual_base={wind} original=6.000000,2.000000")
                    for i in range(1 if phase=="Stand" else 3):
                        frame+=1;png(folder/f"StudioGroundMacro{n}{phase}{i}.png");crouch=int(phase!="Stand")
                        lines.append(f"STUDIO_GROUND_MACRO_SHOT target={n} phase={phase} seq={i} id={identity} role={role} frame={frame} time={frame}.0 wind_mps={wind} gust={gust:.6f} eye_cm=10.0,20.0,30.0 rotation=1.0,2.0,0.0 fov=65.0 root_pixel=1280.0,800.0 grounded=1 crouch={crouch} optical_motion=0")
                        lines.append(f"STUDIO_GROUND_MACRO_FRAMING target={n} phase={phase} seq={i} first_person=1 near_nonblocking_corridor=1 root_pixel=1280.0,840.0 upper_pixel=1280.0,760.0 height_cm=20.0 eye_distance_cm=160.0 optical_visibility=0")
                        if phase!="Stand":lines.append(f"STUDIO_GROUND_MOTION_LIGHT target={n} phase={phase} seq={i} actual={light}")
                lines.append(f"STUDIO_GROUND_MOTION_RESTORE target={n} wind=6.000000,2.000000")
                lines.append(f"STUDIO_GROUND_MOTION_FOV_RESTORE target={n} option=0 persistent_write=0")
            lines+=["STUDIO_GROUND_MOTION_CAPTURE PASS targets=2 arms=4 samples=3 matched_camera=1 matched_light=1 optical_motion=0 contact_claim=0 release=0","LogExit: Exiting."]
            raw="\n".join(lines);art={"actual_ground_art_positions":{"unique_positions":5}}
            q=inspect_motion(raw,profile,art);self.assertEqual(q["actual_raster_count"],26);self.assertFalse(q["optical_motion_qualified"]);self.assertTrue(q["results"]["BankCelandine"]["breeze_gust_coverage"])
            for bad in (raw.replace("fov=65.0","fov=90.0",1),raw.replace("before_wind=1","before_wind=0",1),raw.replace("option=0 persistent_write=0","option=90 persistent_write=0",1),raw.replace("first_person=1","first_person=0",1),raw.replace("upper_pixel=1280.0,760.0","upper_pixel=1280.0,830.0",1),raw.replace("actual="+light,"actual="+light.replace("1000","2000"),1),raw.replace("wind_mps=0.000000,0.000000","wind_mps=6.000000,2.000000",1),raw.replace("STUDIO_GROUND_MOTION_RESTORE target=BankCelandine wind=6.000000,2.000000","STUDIO_GROUND_MOTION_RESTORE target=BankCelandine wind=0.000000,0.000000")):
                with self.assertRaises(ValueError):inspect_motion(bad,profile,art)
    def test_source_separate_admission(self):
        root=Path(__file__).resolve().parents[2];s=(root/"Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp").read_text(encoding="utf8")
        for term in ("StudioGroundAccentMotion","FIntPoint(2560,1600)","MotionNames","MotionOriginalWind","ApplyLocalWindEdit","StudioMacroLighting(CurrentLight)","RestoreMotionWind()","GroundMotion?(ExplorerCrouch::Lowered(Walker)?64.:36.)","matched camera drifted","STUDIO_GROUND_MOTION_FRAMING_REJECT","STUDIO_GROUND_MOTION_CROUCH_ADMITTED","Options.FieldOfView=65","RestoreMotionFov()"):
            self.assertIn(term,s)
        self.assertNotIn("SetStudioWind(",s);self.assertIn('TEXT("StudioGroundAccentMotion")',(root/"Source/UnwrittenLands/WildwoodStudio/StudioRoute.h").read_text())
if __name__=="__main__":unittest.main()
