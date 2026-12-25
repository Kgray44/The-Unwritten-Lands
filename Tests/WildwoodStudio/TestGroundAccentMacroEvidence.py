import tempfile,unittest,zlib,struct
from pathlib import Path
from GroundAccentMacroEvidence import EXPECTED,inspect_macro
def png(path,color):
    def chunk(tag,data):
        return struct.pack(">I",len(data))+tag+data+struct.pack(">I",zlib.crc32(tag+data)&0xffffffff)
    w,h=1280,720
    line=b"\0"+bytes(color)*w
    path.write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",w,h,8,2,0,0,0))+chunk(b"IDAT",zlib.compress(line*h))+chunk(b"IEND",b""))
class MacroEvidenceTest(unittest.TestCase):
    def test_exact_target_wind_contact_pending(self):
        # Synthetic parser-only raster fixtures, not game screenshots.
        with tempfile.TemporaryDirectory(dir=Path(__file__).resolve().parent) as tmp:
            profile=Path(tmp);folder=profile/"Saved/Screenshots";folder.mkdir(parents=True)
            lines=[];frame=1
            for scene,(identity,role,xy) in EXPECTED.items():
                root=int(role!=20)
                lines.append(f"STUDIO_GROUND_MACRO_SEAT target={scene} id={identity} root_xy_m={xy[0]:.5f},{xy[1]:.5f} seat_xy_m={xy[0]+2:.5f},{xy[1]:.5f} diagnostic_relocation=1")
                lines.append(f"STUDIO_COVERAGE_ITEM scene={scene} role={role} variant=1 id={identity} source=/Game/RealAsset.Test heel_cm=V(X=1.0, Y=2.0, Z=3.0) floor_cm=V(X=1.0, Y=2.0, Z=3.2) burial_cm=0.2 error_cm=0.0 mesh_collision=0 proxy_collision=0 rooted={root} wpo={root} native=1")
                lines.append(f"STUDIO_GROUND_MACRO_TEXTURES target={scene} material=/Game/RealAsset.Material exact_sources=3 full_2k=3 resident=1")
                for phase,n,crouch in (("Stand",1,0),("Wind",4,1)):
                    for i in range(n):
                        png(folder/f"StudioGroundMacro{scene}{phase}{i}.png",(frame,31,71));frame+=1
                        lines.append(f"STUDIO_GROUND_MACRO_SHOT target={scene} phase={phase} seq={i} id={identity} role={role} frame={frame} time={frame}.1 wind_mps=1.1,0.2 gust=0.4 eye_cm=1.0,2.0,3.0 rotation=-30.0,12.0,0.0 fov=90.0 root_pixel=640.0,360.0 grounded=1 crouch={crouch} optical_motion=0")
                        lines.append(f"STUDIO_GROUND_MACRO_FRAMING target={scene} phase={phase} seq={i} first_person=1 near_nonblocking_corridor=1 root_pixel=640.0,370.0 upper_pixel=640.0,350.0 height_cm=20.0 eye_distance_cm=220.0 optical_visibility=0")
                if role==20:lines.append(f"STUDIO_GROUND_MACRO_FOOT target={scene} id={identity} eligible=0 static_branch=1 contact_claim=0")
                else:lines.append(f"STUDIO_GROUND_MACRO_FOOT target={scene} id={identity} eligible=1 moved_cm=220.0 nearest_pawn_cm=31.0 grounded=1 contact_claim=0")
            lines+=["STUDIO_GROUND_MACRO_CAPTURE PASS targets=3 ordinary_view=1 optical_motion=0 foot_interaction_requires_readback=1 release=0","LogExit: Exiting."]
            raw="\n".join(lines);art={"actual_ground_art_positions":{"contact_stable_ids":[EXPECTED["BankTuft"][0]]}}
            out=inspect_macro(raw,profile,art)
            self.assertEqual(len(out["frames"]),15);self.assertTrue(out["actual_foot"]["BankTuft"]["exact_target_contact_proxy_observed"])
            self.assertEqual(out["rendered_differential_motion"],"NOT_MEASURED")
            self.assertFalse(out["actual_foot"]["ForestBranch"]["eligible"])
            for bad in (raw.replace("first_person=1","first_person=0"),raw.replace("upper_pixel=640.0,350.0","upper_pixel=640.0,369.0"),raw.replace("eye_distance_cm=220.0","eye_distance_cm=480.0"),raw.replace("STUDIO_COVERAGE_ITEM scene=BankCelandine",next(x for x in lines if x.startswith("STUDIO_COVERAGE_ITEM scene=BankCelandine"))+"\nSTUDIO_COVERAGE_ITEM scene=BankCelandine"),raw.replace("seat_xy_m=74.98624","seat_xy_m=78.98624"),raw.replace("phase=Wind seq=2 id="+EXPECTED["BankTuft"][0],"phase=Wind seq=9 id="+EXPECTED["BankTuft"][0]),raw.replace("full_2k=3","full_2k=2"),raw.replace("eligible=0 static_branch=1","eligible=1 static_branch=1"),raw.replace("fov=90.0 root_pixel=640.0,360.0","fov=90.0 root_pixel=0.0,360.0")):
                with self.assertRaises(ValueError):inspect_macro(bad,profile,art)
if __name__=="__main__":unittest.main()
