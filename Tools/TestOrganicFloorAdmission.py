import copy,json,unittest
from pathlib import Path
from OrganicFloorAdmission import *
class Admission(unittest.TestCase):
    def setUp(self):
        self.pins=json.loads((Path(__file__).parent/"OrganicFloorSourcePins.json").read_text())
        self.rows={}
        for n,(a,k) in PARAMETERS.items():
            f=ROOT+"T_"+n+".uasset";self.rows[f]=dict(package=f,asset=a,role=k,parameter=n,source_sha256=self.pins[n][0],source_bytes=self.pins[n][1],sha256="a"*64,bytes=1,license="CC0",derived=True,source="https://polyhaven.com/a/"+a,srgb=k=="Base",compression={"Base":"TC_DEFAULT","Normal":"TC_NORMALMAP","ORH":"TC_MASKS"}[k])
        self.g=dict(runtime_code_sha256=SHA,prior_runtime_code_sha256=PRIOR,ecology_policy=POLICY,minimum_scan_share=.42,ecology_default=1.,organic_study=dict(prior_receipt_sha256="b"*64,prior_v3_shader_sha256=PRIOR,source_scan_share_floor=.42,native_compile_errors=[],fresh_verified=True,fresh_shader_sha256=SHA,fresh_original_wires_preserved=True,fresh_semantics_preserved=True,fresh_default=1.,fresh_dependency_count=17,textures=list(self.rows.values()),fresh_texture_bindings={r["parameter"]:"/Game/"+str(PurePosixPath(f).relative_to("Content").with_suffix("")) for f,r in self.rows.items()}))
    def test_exact(self):self.assertTrue(validate(self.g,self.rows,self.pins))
    def test_tampered(self):
        for field,value in (("source_sha256","c"*64),("srgb",None),("role","fake"),("license","unknown"),("parameter","fake")):
            g,rows=copy.deepcopy((self.g,self.rows));next(iter(rows.values()))[field]=value
            with self.assertRaises(AssertionError):validate(g,rows,self.pins)
    def test_fresh_required(self):
        for key in ("fresh_verified","fresh_semantics_preserved","fresh_original_wires_preserved","fresh_texture_bindings"):
            g=copy.deepcopy(self.g);g["organic_study"].pop(key)
            with self.assertRaises(AssertionError):validate(g,self.rows,self.pins)
    def test_extra_and_missing(self):
        for rows in ({**self.rows,ROOT+"rogue.uasset":{}},dict(list(self.rows.items())[1:])):
            with self.assertRaises(AssertionError):validate(self.g,rows,self.pins)
    def test_v5_preserves_v4_and_requires_fresh_finish(self):
        g=copy.deepcopy(self.g)
        g.update(runtime_code_sha256=FINISH_SHA,prior_runtime_code_sha256=SHA,ecology_policy=FINISH_POLICY)
        g["organic_finish"]={**g["organic_study"],"prior_v4_shader_sha256":SHA,"late_coverage_cap":.88,"default":1.,"fresh_shader_sha256":FINISH_SHA}
        self.assertTrue(validate_finish(g,self.rows,self.pins))
        for key,value in (("fresh_verified",False),("late_coverage_cap",1.),("fresh_shader_sha256",SHA),("fresh_texture_bindings",{}),("default",0.)):
            bad=copy.deepcopy(g);bad["organic_finish"][key]=value
            with self.assertRaises(AssertionError):validate_finish(bad,self.rows,self.pins)
        self.assertTrue(validate(self.g,self.rows,self.pins))
    def test_v7_exact_new_control_and_prior_source_chain(self):
        g=copy.deepcopy(self.g)
        def proof(previous,prior_hash,sha,cap):
            return {**g["organic_study"],previous:prior_hash,"late_coverage_cap":cap,"default":1.,"fresh_shader_sha256":sha}
        g["organic_finish"]=proof("prior_v4_shader_sha256",SHA,FINISH_SHA,.88)
        g["organic_glade"]={**proof("prior_v5_shader_sha256",FINISH_SHA,GLADE_SHA,.94),
            "prior_receipt_sha256":"80a74031770d4958788b7d70aca3f664e979e63ff81997b5a0754c3f7b4cf9ba"}
        g.update(runtime_code_sha256=UPLAND_SHA,prior_runtime_code_sha256=GLADE_SHA,ecology_policy=UPLAND_POLICY)
        g["organic_upland"]={**proof("prior_v6_shader_sha256",GLADE_SHA,UPLAND_SHA,.94),
            "prior_receipt_sha256":"3cb5d0e593a80ebba7e27cc848b2fd706e42a0e2cf48f8aa8cd512bd3f72a668"}
        self.assertTrue(validate_upland(g,self.rows,self.pins))
        for field,value in (("fresh_verified",False),("prior_receipt_sha256","b"*64),("fresh_texture_bindings",{}),("default",0.)):
            bad=copy.deepcopy(g);bad["organic_upland"][field]=value
            with self.assertRaises(AssertionError):validate_upland(bad,self.rows,self.pins)
if __name__=="__main__":unittest.main()
