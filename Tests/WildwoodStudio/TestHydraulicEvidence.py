import math,struct,tempfile,unittest,zlib
from pathlib import Path
from HydraulicEvidence import inspect,REGIONS
def png_fixture(path,seed):
    # Synthetic parser fixture, never native or visual evidence.
    h=struct.pack(">IIBBBBB",1280,720,8,2,0,0,0)
    def chunk(kind,data):return struct.pack(">I",len(data))+kind+data+struct.pack(">I",zlib.crc32(kind+data)&0xffffffff)
    pixels=b"".join(b"\x00"+bytes(((i*19+y*17+seed*(i%9))%256 for i in range(1280*3))) for y in range(720))
    path.write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",h)+chunk(b"IDAT",zlib.compress(pixels))+chunk(b"IEND",b""))
def fixture():
    lines=[
        "STUDIO_COVERAGE_LOCAL PASS regions=6 diagnostic_relocations=1 local_walks=6 close_ground=6",
        "STUDIO_WORLD ready=1 version=2 seed=57494c44574f4f44 digest=1234abcd mesh_vertices=750000 triangles=1500000 water_triangles=1000",
        "STUDIO_HYDRAULIC_STAGE revision=1 design_channel_nodes=300 bankfull_lowered=233 max_drop_m=1.197 new_terrain_digest=1234abcd",
        "STUDIO_HYDRAULIC_PONDS basins=10 lowered_nodes=235 max_drop_m=1.028 connected_spill=1",
        "STUDIO_HYDRAULIC_MESH vertices=700 faces=1000 wet_area_m2=1368.690 steep_area_m2=0.001 max_grade=1.129 material=/Game/UnwrittenLands/Environment/M_RiverOutlet.M_RiverOutlet inland_uv=1 flow_solved=0",
        "STUDIO_HYDRAULIC_SECTION vertices=700 faces=1000 wet_area_m2=1368.690000 steep_area_m2=0.001000 max_grade=1.129000 max_water_error_cm=0.001 actual_section=1 material_abi=1",
    ]
    coords={"Forest":"-72,-96","Bank":"32,24","Raised":"-40,80","Slope":"124,-58","Offtrail":"-80,64","ForestReturn":"-72,-96","BankReference":"32,24","ArrivalReference":"-36,-92","Shore":"-232,84"}
    for name,xy in coords.items():
        lines.append(f"STUDIO_HYDRAULIC_REGION scene={name} xy_m={xy} dry=1 depth_m=0 faces=100 probes=32 wet_contacts=30 shallow=2 area_m2=50 steep_area_m2=0 wet_steep_m2=0 cross_steep_m2=0 max_grade=.342 max_water_error_cm=.001 max_ground_error_cm=.01 max_contact_error_cm=.001 material_abi=1 actual_section=1")
        if name in set(REGIONS)|{"Shore"}:
            lines.append(f"STUDIO_HYDRAULIC_VIEW scene={name} requested_xy_m={xy} actual_xy_m={xy} camera_world_cm=100,200,300 yaw=-90 pitch=-4 fov=90 matched_bank_position={int(name=='Bank')}")
    lines.extend(["STUDIO_HYDRAULIC_SHORE_WET xy_m=-234,84 depth_m=.5 surface_m=0 error_cm=.001 actual_contact=1",
                  "STUDIO_HYDRAULIC_SHORE_CORRIDOR required_cm=350 physical_samples=14",
                  "STUDIO_HYDRAULIC_SHORE_PASS actual_walk_cm=200 dry=1 actual_input=1"])
    return "\n".join(lines)
class HydraulicEvidenceTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory();cls.root=Path(cls.tmp.name)
        folder=cls.root/"Saved"/"Screenshots";folder.mkdir(parents=True)
        for i,n in enumerate(("StudioCoverageBankWide","StudioCoverageSlopeWide","StudioHydraulicShoreWide","StudioHydraulicShoreWalked"),1):png_fixture(folder/(n+".png"),i)
    @classmethod
    def tearDownClass(cls):cls.tmp.cleanup()
    def test_complete_native_shape_keeps_visual_pending(self):
        x=inspect(fixture(),self.root);self.assertFalse(x["release_eligible"]);self.assertFalse(x["flow_solved"]);self.assertTrue(x["renderer_visual_review_required"])
    def test_reject_missing_geometry_or_old_digest(self):
        s=fixture();bad=(s.replace("faces=1000 wet_area","faces=999 wet_area",1),s.replace("1234abcd","19500586"))
        for b in bad:
            with self.assertRaises(ValueError):inspect(b,self.root)
    def test_reject_numerical_cross_sheet_or_bad_match(self):
        s=fixture();bad=(s.replace("scene=BankReference xy_m=32,24 dry=1 depth_m=0 faces=100 probes=32 wet_contacts=30 shallow=2 area_m2=50 steep_area_m2=0 wet_steep_m2=0 cross_steep_m2=0","scene=BankReference xy_m=32,24 dry=1 depth_m=0 faces=100 probes=32 wet_contacts=30 shallow=2 area_m2=50 steep_area_m2=1 wet_steep_m2=1 cross_steep_m2=1"),
                       s.replace("matched_bank_position=1","matched_bank_position=0"))
        for b in bad:
            with self.assertRaises(ValueError):inspect(b,self.root)
    def test_reject_missing_original_coverage_or_shore(self):
        s=fixture()
        for prefix in ("STUDIO_COVERAGE_LOCAL PASS","STUDIO_HYDRAULIC_SHORE_PASS","STUDIO_HYDRAULIC_SHORE_WET"):
            with self.assertRaises(ValueError):inspect("\n".join(x for x in s.splitlines() if not x.startswith(prefix)),self.root)
if __name__=="__main__":unittest.main()
