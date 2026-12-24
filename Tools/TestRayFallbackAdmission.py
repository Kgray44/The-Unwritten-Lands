import copy,unittest
import RayFallbackAdmission as R
class FallbackPolicy(unittest.TestCase):
    def setUp(self):
        native=dict(shape="Voxelize",voxel_opacity=False,voxel_ndf=True,enabled=True,materials=["foliage"],source_signature={"dynamic_wind_enabled":True,"dynamic_wind_groups":[1]},ray_min_lod=0,support_ray_tracing=True,lods=[dict(vertices=16,sections=1,materials=[0])],fallback_target="Auto",fallback_relative_error=1.)
        rows=[dict(package=p,old_sha256="a"*64,new_sha256="b"*64,before=copy.deepcopy(native),after=dict(copy.deepcopy(native),fallback_target="RELATIVE_ERROR",fallback_relative_error=.25)) for p in R.MESHES]
        receipt=[dict(package=x["package"],sha256=x["new_sha256"]) for x in rows]+[dict(package=f"Content/Other/asset{i}.uasset",sha256="d"*64) for i in range(496)]
        w=dict(before_receipt_sha256=R.PRIOR,fresh_verified=True,fresh_settings_and_source_signatures=True,target_relative_error=.25,author_sha256="c"*64)
        self.raw=dict(native_ray_fallback_trial=w);self.rows=receipt;self.pins=dict(witness=copy.deepcopy(w),receipt_sha256="e"*64,rows=rows)
    def test_exact(self):
        self.assertTrue(R.validate(self.raw,self.rows,"e"*64,pins=self.pins))
        self.assertFalse(R.validate({},self.rows,"e"*64,pins=self.pins))
    def test_corruption(self):
        self.assertRaises(AssertionError,R.validate,self.raw,self.rows,"f"*64,pins=self.pins)
        for key,val in (("fallback_relative_error",1.),("materials",["wrong"]),("voxel_opacity",True),("source_signature",{})):
            pins=copy.deepcopy(self.pins);pins["rows"][0]["after"][key]=val
            self.assertRaises(AssertionError,R.validate,self.raw,self.rows,"e"*64,pins=pins)
if __name__=="__main__":unittest.main()
