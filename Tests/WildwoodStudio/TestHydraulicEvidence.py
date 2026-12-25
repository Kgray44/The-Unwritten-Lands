import math,struct,tempfile,unittest,zlib
from pathlib import Path
from HydraulicEvidence import inspect,inspect_close,REGIONS
def png_fixture(path,seed):
    # Synthetic parser fixture, never native or visual evidence.
    h=struct.pack(">IIBBBBB",1280,720,8,2,0,0,0)
    def chunk(kind,data):return struct.pack(">I",len(data))+kind+data+struct.pack(">I",zlib.crc32(kind+data)&0xffffffff)
    pixels=b"".join(b"\x00"+bytes(((i*19+y*17+seed*(i%9))%256 for i in range(1280*3))) for y in range(720))
    path.write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",h)+chunk(b"IDAT",zlib.compress(pixels))+chunk(b"IEND",b""))
def fixture():
    lines=[
        "STUDIO_COVERAGE_LOCAL PASS regions=6 diagnostic_relocations=1 local_walks=6 close_ground=6",
        "STUDIO_WORLD ready=1 version=2 seed=57494c44574f4f44 digest=eb983d61 mesh_vertices=751025 triangles=1500000 water_triangles=87131",
        "STUDIO_HYDRAULIC_STAGE revision=1 design_channel_nodes=300 bankfull_lowered=233 max_drop_m=1.197 new_terrain_digest=eb983d61",
        "STUDIO_HYDRAULIC_PONDS basins=10 lowered_nodes=235 max_drop_m=1.028 connected_spill=1",
        "STUDIO_HYDRAULIC_MESH vertices=52000 source_unique_vertices=51548 faces=87131 wet_area_m2=28446.851 steep_area_m2=260.097 max_grade=1.878017 material=/Game/UnwrittenLands/Environment/M_RiverOutlet.M_RiverOutlet inland_uv=1 flow_solved=0",
        "STUDIO_HYDRAULIC_SECTION vertices=52000 faces=87131 wet_area_m2=28446.851071 steep_area_m2=260.097248 max_grade=1.878017 max_water_error_cm=0.001 actual_section=1 material_abi=1 sections=3 source_indices=1",
        "STUDIO_HYDRAULIC_RAPIDS ordinary_faces=83450 rapid_faces=3623 shallow_edge_faces=58 rapid_area_m2=613.164671 shallow_area_m2=.177546 unsupported_faces=0 unsupported_steep_m2=0 design_width_m=5.682 actual_width_m=6.296 edge_overshoot_m=.935542 max_cross=.476952 max_grade=1.878017 flow_solved=0",
    ]
    for i,(role,verts,faces,area) in enumerate((("ordinary",49000,83450,27833.508854),("rapid",2800,3623,613.164671),("shallow_edge",200,58,.177546))):
        lines.append(f"STUDIO_HYDRAULIC_ROLE section={i} role={role} vertices={verts} faces={faces} source_indices=1 collision=0 actual_section=1 flow_solved=0")
        lines.append(f"STUDIO_HYDRAULIC_ACTUAL_ROLE section={i} role={role} vertices={verts} faces={faces} area_m2={area} probes=16 wet_contacts={0 if i==2 else 12} shallow={16 if i==2 else 4} exact_source=1 actual_section=1 material_abi=1 flow_solved=0")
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
        for i,n in enumerate(("StudioCoverageBankWide","StudioCoverageSlopeWide","StudioHydraulicShoreWide","StudioHydraulicShoreWalked","StudioCoverageBankGround","StudioCoverageBankGroundShifted","StudioHydraulicPondOutletLow","StudioHydraulicPondOutletShifted"),1):png_fixture(folder/(n+".png"),i)
    @classmethod
    def tearDownClass(cls):cls.tmp.cleanup()
    def test_complete_native_shape_keeps_visual_pending(self):
        x=inspect(fixture(),self.root);self.assertFalse(x["release_eligible"]);self.assertFalse(x["flow_solved"]);self.assertTrue(x["renderer_visual_review_required"])
    def test_reject_missing_geometry_or_old_digest(self):
        s=fixture();bad=(s.replace("faces=87131 wet_area","faces=87130 wet_area",1),s.replace("eb983d61","19500586"))
        for b in bad:
            with self.assertRaises(ValueError):inspect(b,self.root)
    def test_reject_duplicate_missing_or_unsupported_registered_rapid(self):
        s=fixture();bad=(s.replace("role=rapid vertices=2800 faces=3623","role=rapid vertices=2800 faces=3624",1),
                       s.replace("unsupported_faces=0","unsupported_faces=1"),s.replace("actual_width_m=6.296","actual_width_m=10.0"),
                       s.replace("shallow_area_m2=.177546","shallow_area_m2=10.0"),s.replace("exact_source=1","exact_source=0",1),s.replace("wet_contacts=0 shallow=16","wet_contacts=1 shallow=15"),
                       "\n".join(x for x in s.splitlines() if not x.startswith("STUDIO_HYDRAULIC_ACTUAL_ROLE section=2")))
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

    def close_fixture(self,contact=True,damp=.1):
        lines=["STUDIO_HYDRAULIC_OUTLET basin=1 shared_stage_m=10 xy_m=30,20 actual_surface_m=10 actual_depth_m=.5 contact_error_cm=.001 connected_spill=1 flow_solved=0",
               "STUDIO_HYDRAULIC_OUTLET_CORRIDOR required_cm=100 physical_samples=4 dry_capsule=1"]
        for i in range(9):
            depth=.5 if i>=4 else 0
            lines.append(f"STUDIO_HYDRAULIC_DEPTH_PROFILE index={i} xy_m=30,{i} terrain_m={10-depth} stage_m=10 depth_m={depth} wet={int(depth>.025)}")
        for scene in ("Bank","PondOutletBefore","PondOutlet"):
            lines.append(f"STUDIO_HYDRAULIC_LOW scene={scene} actual_cm={0 if scene.endswith('Before') else 50} crouched=1 grounded=1 actual_xy_m=30,20 camera_world_cm=100,200,300 yaw=0 pitch=-35")
        for scene in ("Bank","PondOutlet"):
            lines.append(f"STUDIO_HYDRAULIC_CONTACT_BEGIN scene={scene} leaves=2 twigs=2 roots=2 dry_leaves=2 dry_twigs=2 weather_wet=0 rain=0 actual_opportunity=1")
            if contact:
                for i,code,name,root in [(1,404,"BirchTorn",0),(2,407,"ForkedTwig",0),(3,503,"Living",1)]:
                    mesh=f"/Game/UnwrittenLands/Verdant/Arbor/SM_Litter_{name}.SM_Litter_{name}" if not root else "/Game/Foundry/SM_Living.SM_Living"
                    lines.append(f"GROUND_WITNESS_MOVE index={i} code={code} mesh={mesh} speed=120 landing=0 wet={damp} rain=0 distance=3 lift=1 broken=0 pieces=1 active=1 resting=0 rooted={root}")
                    lines.append(f"STUDIO_LIFE_SOLE serial={i} side=0 physical=1 speed=120 landing=0 wet={damp} rain=0 groups=2 moved=1 snaps=0 snap_sound=0 dust=0 active=1")
                    lines.append(f"STUDIO_LIFE_RESTORE index={i} settled=1 actual=1 rooted={root}")
                    if not root:lines.append(f"STUDIO_LIFE_SETTLE index={i} rooted=0 broken=0 actual_delta_or_gap_cm=3")
                lines.append("GROUND_WITNESS_ROOT_RECOVER index=3 heel_error_cm=.01 peak_bend_rad=.1 end_bend_rad=0")
            lines.append(f"STUDIO_HYDRAULIC_CONTACT_END scene={scene} settled=1")
        return "\n".join(lines)
    def test_close_actual_scope_qualifies_only_measured_dry_contact(self):
        folder=self.root/"Saved"/"Screenshots"
        good=inspect_close(self.close_fixture(),folder)
        self.assertEqual(good["ground_contact"]["Bank"]["status"],"MEASURED_ACTUAL_LEAF_TWIG_ROOT_CONTACT")
        for missing in (self.close_fixture(False),self.close_fixture(True,.3)):
            bad=inspect_close(missing,folder);self.assertEqual(bad["ground_contact"]["Bank"]["status"],"NOT_QUALIFIED_ACTUAL_CONDITIONS_OR_CONTACT")

if __name__=="__main__":unittest.main()
